// Plugins' audio effects (effect.lua, docs/plugins.md "Audio effects").
//
// Each runs in a Lua state of its own, apart from the plugin's main.lua, on
// the audio engine's decoder thread: the main thread only creates it and
// sets its parameters (under a lock). The state has the standard library
// without anything that reaches outside it or catches errors (no load,
// require, pcall: a block that runs late must fail), 16 MB of memory, and a
// deadline per block.

#include "app/Plugins.h"

#include <QFile>
#include <QPointer>
#include <QCoreApplication>
#include <QVariantMap>

#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <mutex>

namespace PluginsApi {

using Clock = std::chrono::steady_clock;

struct Effect
{
    lua_State *L = nullptr;
    std::size_t memory = 0;
    Clock::time_point deadline;
    bool timedOut = false;
    std::atomic<bool> failed{false};
    QPointer<Plugins> host;
    QString pluginId;
    QByteArray logPrefix;
    int processRef = LUA_NOREF;
    int blockRef = LUA_NOREF;
    int paramsRef = LUA_NOREF;
    lua_Integer blockSize = 0; // samples in `block` last time

    std::mutex paramsMutex;
    QVariantMap params;       // guarded by paramsMutex
    bool paramsChanged = true; // guarded by paramsMutex

    // Keeping up: processing time against the length of the audio processed.
    Clock::duration work{};
    double audioSeconds = 0;

    ~Effect()
    {
        if (L) {
            deadline = Clock::now() + std::chrono::seconds(1); // for __gc metamethods
            timedOut = false;
            lua_close(L);
        }
    }
};

} // namespace PluginsApi

namespace {

using PluginsApi::Effect;
using Clock = std::chrono::steady_clock;

constexpr std::size_t kMemoryLimit = 16 * 1024 * 1024;
constexpr int kHookEvery = 10000;
constexpr auto kStartLimit = std::chrono::seconds(1);
// A block may take its own length, but at least this (the scheduler, the
// garbage collector); over two seconds of audio, at most 80% of the time.
constexpr auto kMinBlockLimit = std::chrono::milliseconds(100);
constexpr double kMaxLoad = 0.8;
constexpr double kLoadWindow = 2.0; // seconds of audio
constexpr float kMaxSample = 8.0f;  // a broken effect shouldn't blow the speakers
const char *const kMemoryMessage = "ran out of memory (an audio effect may use 16 MB at most)";
const char *const kTimeoutMessage = "effect.lua is too slow: it can't keep up with the music";

Effect &effectOf(lua_State *L)
{
    return **static_cast<Effect **>(lua_getextraspace(L));
}

void *allocate(void *ud, void *ptr, size_t osize, size_t nsize)
{
    auto *e = static_cast<Effect *>(ud);
    const std::size_t old = ptr ? osize : 0;
    if (nsize == 0) {
        e->memory -= old;
        std::free(ptr);
        return nullptr;
    }
    if (nsize > old && e->memory - old + nsize > kMemoryLimit)
        return nullptr;
    void *block = std::realloc(ptr, nsize);
    if (block)
        e->memory = e->memory - old + nsize;
    return block;
}

void timeHook(lua_State *L, lua_Debug *)
{
    Effect &e = effectOf(L);
    if (e.timedOut || Clock::now() > e.deadline) {
        e.timedOut = true;
        luaL_error(L, "%s", kTimeoutMessage);
    }
}

int traceback(lua_State *L)
{
    const char *message = lua_tostring(L, 1);
    luaL_traceback(L, L, message ? message : "(error object is not a string)", 1);
    return 1;
}

int print(lua_State *L)
{
    QStringList parts;
    const int n = lua_gettop(L);
    luaL_checkstack(L, n, "too many values to print");
    for (int i = 1; i <= n; ++i)
        parts.append(QString::fromUtf8(luaL_tolstring(L, i, nullptr)));
    qInfo().noquote() << effectOf(L).logPrefix << parts.join(QLatin1Char('\t'));
    return 0;
}

// Opens the libraries and runs effect.lua (its code is the light userdata at
// 1), which must return the process function.
int open(lua_State *L)
{
    const auto *code = static_cast<const QByteArray *>(lua_touserdata(L, 1));
    luaL_requiref(L, LUA_GNAME, luaopen_base, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1);
    lua_pop(L, 5);
    lua_pushglobaltable(L);
    for (const char *name : {"dofile", "loadfile", "load", "require", "pcall", "xpcall", "collectgarbage"}) {
        lua_pushnil(L);
        lua_setfield(L, -2, name);
    }
    lua_pushcfunction(L, print);
    lua_setfield(L, -2, "print");
    lua_pop(L, 1);

    Effect &e = effectOf(L);
    const QByteArray chunkName = '@' + e.pluginId.toUtf8() + "/effect.lua";
    if (luaL_loadbufferx(L, code->constData(), code->size(), chunkName.constData(), "t") != LUA_OK)
        lua_error(L);
    lua_call(L, 0, 1);
    if (!lua_isfunction(L, -1))
        luaL_error(L, "effect.lua must return a function: process(block, params)");
    e.processRef = luaL_ref(L, LUA_REGISTRYINDEX);
    lua_newtable(L);
    e.blockRef = luaL_ref(L, LUA_REGISTRYINDEX);
    lua_newtable(L);
    e.paramsRef = luaL_ref(L, LUA_REGISTRYINDEX);
    return 0;
}

void pushValue(lua_State *L, const QVariant &v)
{
    switch (v.typeId()) {
    case QMetaType::Bool: lua_pushboolean(L, v.toBool()); break;
    case QMetaType::Double: lua_pushnumber(L, v.toDouble()); break;
    case QMetaType::LongLong: lua_pushinteger(L, v.toLongLong()); break;
    default: lua_pushstring(L, v.toString().toUtf8().constData());
    }
}

struct Block
{
    float *samples;
    qsizetype frames;
    int rate;
    quint64 stream;
};

// process(block, params) on one block (light userdata Block at 1).
int run(lua_State *L)
{
    Effect &e = effectOf(L);
    const Block &b = *static_cast<const Block *>(lua_touserdata(L, 1));

    QVariantMap params;
    bool changed = false;
    {
        std::lock_guard lock(e.paramsMutex);
        if (e.paramsChanged) {
            params = e.params;
            e.paramsChanged = false;
            changed = true;
        }
    }
    lua_rawgeti(L, LUA_REGISTRYINDEX, e.paramsRef);
    const int paramsTable = lua_gettop(L);
    if (changed) {
        lua_pushnil(L);
        while (lua_next(L, paramsTable)) { // clear it, keeping the table
            lua_pop(L, 1);
            lua_pushvalue(L, -1);
            lua_pushnil(L);
            lua_rawset(L, paramsTable);
        }
        for (auto it = params.cbegin(); it != params.cend(); ++it) {
            pushValue(L, it.value());
            lua_setfield(L, paramsTable, it.key().toUtf8().constData());
        }
    }

    lua_rawgeti(L, LUA_REGISTRYINDEX, e.blockRef);
    const int block = lua_gettop(L);
    const lua_Integer n = lua_Integer(b.frames) * 2;
    lua_pushinteger(L, lua_Integer(b.frames));
    lua_setfield(L, block, "frames");
    lua_pushinteger(L, b.rate);
    lua_setfield(L, block, "rate");
    lua_pushinteger(L, lua_Integer(b.stream));
    lua_setfield(L, block, "song");
    for (lua_Integer i = 0; i < n; ++i) {
        lua_pushnumber(L, b.samples[i]);
        lua_rawseti(L, block, i + 1);
    }
    for (lua_Integer i = n; i < e.blockSize; ++i) { // so #block is right
        lua_pushnil(L);
        lua_rawseti(L, block, i + 1);
    }
    e.blockSize = n;

    lua_rawgeti(L, LUA_REGISTRYINDEX, e.processRef);
    lua_pushvalue(L, block);
    lua_pushvalue(L, paramsTable);
    lua_call(L, 2, 0);

    for (lua_Integer i = 0; i < n; ++i) {
        int isNumber = 0;
        lua_rawgeti(L, block, i + 1);
        const double sample = lua_tonumberx(L, -1, &isNumber);
        lua_pop(L, 1);
        b.samples[i] = isNumber && std::isfinite(sample)
                           ? std::clamp(float(sample), -kMaxSample, kMaxSample) : 0.0f;
    }
    return 0;
}

// Runs `fn` with `arg`, protected; the error message, or empty.
QString protectedCall(Effect &e, lua_CFunction fn, void *arg, Clock::duration limit)
{
    lua_State *L = e.L;
    e.deadline = Clock::now() + limit;
    e.timedOut = false;
    lua_pushcfunction(L, traceback);
    lua_pushcfunction(L, fn);
    lua_pushlightuserdata(L, arg);
    const int status = lua_pcall(L, 1, 0, -3);
    QString message;
    if (status != LUA_OK) {
        message = e.timedOut ? QString::fromUtf8(kTimeoutMessage)
                : status == LUA_ERRMEM ? QString::fromUtf8(kMemoryMessage)
                                       : QString::fromUtf8(lua_tostring(L, -1));
        lua_pop(L, 1);
    }
    lua_pop(L, 1); // traceback
    return message;
}

void fail(Effect &e, const QString &message)
{
    if (e.failed.exchange(true))
        return;
    // To the main thread; qApp outlives the audio engine's thread.
    QMetaObject::invokeMethod(qApp, [host = e.host, id = e.pluginId, effect = &e, message] {
        if (host)
            host->effectFailed(id, effect, message);
    }, Qt::QueuedConnection);
}

void process(Effect &e, float *samples, qsizetype frames, int rate, quint64 stream)
{
    if (e.failed || frames <= 0 || rate <= 0)
        return;
    const double seconds = double(frames) / rate;
    const auto length = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(seconds));
    const auto started = Clock::now();
    Block b{samples, frames, rate, stream};
    const QString error = protectedCall(e, run, &b, std::max<Clock::duration>(length, kMinBlockLimit));
    if (!error.isEmpty()) {
        fail(e, error);
        return;
    }
    e.work += Clock::now() - started;
    e.audioSeconds += seconds;
    if (e.audioSeconds >= kLoadWindow) {
        if (std::chrono::duration<double>(e.work).count() > kMaxLoad * e.audioSeconds)
            fail(e, QString::fromUtf8(kTimeoutMessage));
        e.work = {};
        e.audioSeconds = 0;
    }
}

} // namespace

namespace PluginsApi {

std::shared_ptr<Effect> startEffect(const Plugins::Plugin &p, QString *error)
{
    QFile f(p.dir + QStringLiteral("/effect.lua"));
    if (!f.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("can't open effect.lua: ") + f.errorString();
        return {};
    }
    const QByteArray code = f.readAll();

    auto e = std::make_shared<Effect>();
    e->host = p.host;
    e->pluginId = p.id;
    e->logPrefix = QStringLiteral("[%1 effect]").arg(p.id).toUtf8();
    e->L = lua_newstate(allocate, e.get());
    if (!e->L) {
        *error = QString::fromUtf8(kMemoryMessage);
        return {};
    }
    *static_cast<Effect **>(lua_getextraspace(e->L)) = e.get();
    lua_sethook(e->L, timeHook, LUA_MASKCOUNT, kHookEvery);
    *error = protectedCall(*e, open, const_cast<QByteArray *>(&code), kStartLimit);
    if (!error->isEmpty())
        return {};
    return e;
}

void setEffectParam(Effect &effect, const QString &key, const QVariant &value)
{
    std::lock_guard lock(effect.paramsMutex);
    if (value.isValid())
        effect.params.insert(key, value);
    else
        effect.params.remove(key);
    effect.paramsChanged = true;
}

QVariant effectParam(Effect &effect, const QString &key)
{
    std::lock_guard lock(effect.paramsMutex);
    return effect.params.value(key);
}

AudioEngine::Effect effectFunction(const std::shared_ptr<Effect> &effect)
{
    return [effect](float *samples, qsizetype frames, int rate, quint64 stream) {
        process(*effect, samples, frames, rate, stream);
    };
}

} // namespace PluginsApi
