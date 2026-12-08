// The Lua side of Plugins: each plugin's sandboxed state and the `musica`
// API it gets (docs/plugins.md).
//
// Every call into a plugin goes through call(), a protected call with a
// deadline: an error, a call running over a second, or the plugin's state
// going over its memory limit stops the plugin (Plugins::fail()). Work on a
// plugin's state from outside Lua goes through a C function run by call()
// as well, since a memory error outside a protected call would abort the app.
// Lua is compiled as C++, so its errors unwind through these functions as
// exceptions, running destructors.

#include "app/Paths.h"
#include "app/Plugins.h"
#include "audio/Player.h"
#include "library/Library.h"
#include "library/Playlists.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrl>

// Lua is built as C++ (third_party/lua/CMakeLists.txt): no extern "C".
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {

using Plugin = Plugins::Plugin;
using PluginsApi::Effect;
using Clock = std::chrono::steady_clock;

constexpr std::size_t kMemoryLimit = 64 * 1024 * 1024;
constexpr auto kTimeLimit = std::chrono::milliseconds(1000);
constexpr int kHookEvery = 10000; // instructions between looks at the clock
constexpr int kMaxDepth = 32;     // nested tables in settings values
const char *const kTimeoutMessage = "took too long (a call into a plugin may run for 1 second at most)";
const char *const kMemoryMessage = "ran out of memory (a plugin may use 64 MB at most)";

// Registry keys
const char *const kEventsKey = "musica.events"; // event name → { handlers }
const char *const kLoadedKey = "musica.loaded"; // require()d modules
const char *const kTimerType = "musica.timer";  // metatable of timer handles

// The events plugins can listen to with musica.on().
const char *const kEvents[] = {"track", "state", "position", "queue", "volume", "library", "shutdown"};

constexpr int kMaxRequests = 16;                    // in flight, per plugin
constexpr qint64 kMaxResponse = 16 * 1024 * 1024;   // bytes
constexpr int kDefaultTimeout = 30 * 1000;          // ms

Plugin &pluginOf(lua_State *L)
{
    return **static_cast<Plugin **>(lua_getextraspace(L));
}

// The plugin's allocator: counts its memory and refuses to go over the limit.
void *allocate(void *ud, void *ptr, size_t osize, size_t nsize)
{
    auto *p = static_cast<Plugin *>(ud);
    const std::size_t old = ptr ? osize : 0; // without ptr, osize is a type tag
    if (nsize == 0) {
        p->memory -= old;
        std::free(ptr);
        return nullptr;
    }
    if (nsize > old && p->memory - old + nsize > kMemoryLimit)
        return nullptr; // Lua turns this into a memory error
    void *block = std::realloc(ptr, nsize);
    if (block)
        p->memory = p->memory - old + nsize;
    return block;
}

// Count hook: stops a call that runs past its deadline. Once past it, it
// keeps failing, so code that catches the error (pcall) can't go on.
void timeHook(lua_State *L, lua_Debug *)
{
    Plugin &p = pluginOf(L);
    if (p.timedOut || Clock::now() > p.deadline) {
        p.timedOut = true;
        luaL_error(L, "%s", kTimeoutMessage);
    }
}

int traceback(lua_State *L)
{
    const char *message = lua_tostring(L, 1);
    luaL_traceback(L, L, message ? message : "(error object is not a string)", 1);
    return 1;
}

// Calls the function below `nargs` arguments on the stack, protected and
// with the deadline. False when it failed (and Plugins::fail() was called).
bool call(Plugin &p, int nargs, int nresults = 0)
{
    lua_State *L = p.L;
    if (p.depth++ == 0) {
        p.deadline = Clock::now() + kTimeLimit;
        p.timedOut = false;
    }
    const int handler = lua_gettop(L) - nargs;
    lua_pushcfunction(L, traceback);
    lua_insert(L, handler);
    const int status = lua_pcall(L, nargs, nresults, handler);
    --p.depth;
    if (status == LUA_OK) {
        lua_remove(L, handler);
        return true;
    }
    QString message;
    if (p.timedOut)
        message = QString::fromUtf8(kTimeoutMessage);
    else if (status == LUA_ERRMEM)
        message = QString::fromUtf8(kMemoryMessage);
    else
        message = QString::fromUtf8(lua_tostring(L, -1));
    lua_settop(L, handler - 1);
    p.host->fail(p, message);
    return false;
}

bool usable(const Plugin &p)
{
    return p.L && !p.failing;
}

// After a pcall/xpcall/coroutine.resume inside the plugin: a timeout stays
// an error, so the plugin can't catch its way past the deadline.
int rethrowTimeout(lua_State *L, int, lua_KContext)
{
    if (pluginOf(L).timedOut)
        return luaL_error(L, "%s", kTimeoutMessage);
    return lua_gettop(L);
}

// Wraps the original function (upvalue 1) with rethrowTimeout.
int guarded(lua_State *L)
{
    lua_pushvalue(L, lua_upvalueindex(1));
    lua_insert(L, 1);
    lua_callk(L, lua_gettop(L) - 1, LUA_MULTRET, 0, rethrowTimeout);
    return rethrowTimeout(L, LUA_OK, 0);
}

void guard(lua_State *L, int table, const char *name)
{
    table = lua_absindex(L, table);
    lua_getfield(L, table, name);
    lua_pushcclosure(L, guarded, 1);
    lua_setfield(L, table, name);
}

// load() for text only: precompiled chunks could break out of the sandbox.
int loadText(lua_State *L)
{
    const int n = std::max(lua_gettop(L), 3);
    lua_settop(L, n); // keeps an `env` argument where it is (none stays none)
    lua_pushliteral(L, "t");
    lua_replace(L, 3);
    lua_pushvalue(L, lua_upvalueindex(1));
    lua_insert(L, 1);
    lua_call(L, n, LUA_MULTRET);
    return lua_gettop(L);
}

// Loads `file` (relative to the plugin's folder) as a chunk; errors as Lua errors.
void loadFile(lua_State *L, const QString &file)
{
    const Plugin &p = pluginOf(L);
    QFile f(p.dir + QLatin1Char('/') + file);
    if (!f.open(QIODevice::ReadOnly))
        luaL_error(L, "can't open %s: %s", qUtf8Printable(file), qUtf8Printable(f.errorString()));
    const QByteArray code = f.readAll();
    const QByteArray chunkName = '@' + p.id.toUtf8() + '/' + file.toUtf8();
    if (luaL_loadbufferx(L, code.constData(), code.size(), chunkName.constData(), "t") != LUA_OK)
        lua_error(L);
}

// require("name") or require("folder.name"): the plugin's own .lua files only.
int require(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    static const QRegularExpression valid(QStringLiteral("^[A-Za-z0-9_]+(\\.[A-Za-z0-9_]+)*$"));
    QString module = QString::fromUtf8(name);
    if (!valid.match(module).hasMatch())
        return luaL_error(L, "bad module name '%s' (plugins can only require their own files)", name);
    lua_getfield(L, LUA_REGISTRYINDEX, kLoadedKey);
    if (lua_getfield(L, -1, name) != LUA_TNIL)
        return 1;
    lua_pop(L, 1);
    loadFile(L, module.replace(QLatin1Char('.'), QLatin1Char('/')) + QStringLiteral(".lua"));
    lua_pushstring(L, name);
    lua_call(L, 1, 1);
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        lua_pushboolean(L, 1);
    }
    lua_pushvalue(L, -1);
    lua_setfield(L, -3, name);
    return 1;
}

// --- musica.log, print ------------------------------------------------------

int log(lua_State *L)
{
    QStringList parts;
    const int n = lua_gettop(L);
    luaL_checkstack(L, n, "too many values to log");
    for (int i = 1; i <= n; ++i)
        parts.append(QString::fromUtf8(luaL_tolstring(L, i, nullptr)));
    qInfo().noquote() << QStringLiteral("[%1]").arg(pluginOf(L).id) << parts.join(QLatin1Char('\t'));
    return 0;
}

// --- musica.on ----------------------------------------------------------------

int on(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    bool known = false;
    for (const char *event : kEvents)
        known = known || std::strcmp(event, name) == 0;
    if (!known)
        return luaL_error(L, "unknown event '%s'", name);
    lua_getfield(L, LUA_REGISTRYINDEX, kEventsKey);
    if (lua_getfield(L, -1, name) == LUA_TNIL) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setfield(L, -3, name);
    }
    lua_pushvalue(L, 2);
    lua_rawseti(L, -2, static_cast<lua_Integer>(lua_rawlen(L, -2)) + 1);
    return 0;
}

void pushVariant(lua_State *L, const QVariant &value);

// Runs the handlers of an event (through call()): its name (a C string) and
// its arguments (a QVariantList) come as light userdata, so nothing is
// allocated in the plugin's state outside a protected call.
int emitEvent(lua_State *L)
{
    const auto *name = static_cast<const char *>(lua_touserdata(L, 1));
    const auto *args = static_cast<const QVariantList *>(lua_touserdata(L, 2));
    lua_getfield(L, LUA_REGISTRYINDEX, kEventsKey);
    if (lua_getfield(L, -1, name) != LUA_TTABLE)
        return 0;
    const int handlers = lua_gettop(L);
    const lua_Integer n = static_cast<lua_Integer>(lua_rawlen(L, handlers));
    for (lua_Integer i = 1; i <= n; ++i) {
        lua_rawgeti(L, handlers, i);
        luaL_checkstack(L, static_cast<int>(args->size()), "too many event arguments");
        for (const QVariant &arg : *args)
            pushVariant(L, arg);
        lua_call(L, static_cast<int>(args->size()), 0);
    }
    return 0;
}

// --- musica.timer -------------------------------------------------------------

void dropTimer(Plugin &p, int id)
{
    if (QTimer *t = p.timers.take(id))
        t->deleteLater(); // may be the timer whose timeout is running
    p.timerRefs.remove(id);
}

// Calls a callback kept in the registry (ref at 1), with the QVariant at 3
// (light userdata, optional) as its argument; unrefs it first when it won't
// be called again (2 is true). Timers and HTTP replies use it.
int callRef(lua_State *L)
{
    const int ref = static_cast<int>(lua_tointeger(L, 1));
    const bool last = lua_toboolean(L, 2);
    const auto *arg = static_cast<const QVariant *>(lua_touserdata(L, 3));
    lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
    if (last)
        luaL_unref(L, LUA_REGISTRYINDEX, ref);
    if (arg)
        pushVariant(L, *arg);
    lua_call(L, arg ? 1 : 0, 0);
    return 0;
}

int startTimer(lua_State *L, bool repeat)
{
    Plugin &p = pluginOf(L);
    const lua_Integer ms = luaL_checkinteger(L, 1);
    luaL_argcheck(L, ms >= (repeat ? 10 : 0) && ms <= 24 * 3600 * 1000, 1,
                  repeat ? "between 10 ms and a day" : "between 0 ms and a day");
    luaL_checktype(L, 2, LUA_TFUNCTION);

    auto *handle = static_cast<int *>(lua_newuserdatauv(L, sizeof(int), 0));
    luaL_setmetatable(L, kTimerType);
    lua_pushvalue(L, 2);
    const int ref = luaL_ref(L, LUA_REGISTRYINDEX);

    const int id = p.nextTimer++;
    *handle = id;
    auto *timer = new QTimer(p.context.get());
    timer->setSingleShot(!repeat);
    timer->setInterval(static_cast<int>(ms));
    Plugin *plugin = &p;
    QObject::connect(timer, &QTimer::timeout, timer, [plugin, id, ref, repeat] {
        if (!usable(*plugin) || !plugin->timers.contains(id))
            return;
        if (!repeat)
            dropTimer(*plugin, id);
        lua_pushcfunction(plugin->L, callRef);
        lua_pushinteger(plugin->L, ref);
        lua_pushboolean(plugin->L, !repeat);
        lua_pushlightuserdata(plugin->L, nullptr);
        call(*plugin, 3);
    });
    p.timers.insert(id, timer);
    p.timerRefs.insert(id, ref);
    timer->start();
    return 1;
}

int timerAfter(lua_State *L) { return startTimer(L, false); }
int timerEvery(lua_State *L) { return startTimer(L, true); }

int timerStop(lua_State *L)
{
    const int id = *static_cast<int *>(luaL_checkudata(L, 1, kTimerType));
    Plugin &p = pluginOf(L);
    if (p.timerRefs.contains(id)) {
        luaL_unref(L, LUA_REGISTRYINDEX, p.timerRefs.value(id));
        dropTimer(p, id);
    }
    return 0;
}

int timerActive(lua_State *L)
{
    const int id = *static_cast<int *>(luaL_checkudata(L, 1, kTimerType));
    lua_pushboolean(L, pluginOf(L).timers.contains(id));
    return 1;
}

// --- Lua values ↔ JSON (settings) ---------------------------------------------

QJsonValue toJson(lua_State *L, int index, int depth)
{
    index = lua_absindex(L, index);
    switch (lua_type(L, index)) {
    case LUA_TNIL:
        return QJsonValue::Null;
    case LUA_TBOOLEAN:
        return lua_toboolean(L, index) != 0;
    case LUA_TNUMBER:
        if (lua_isinteger(L, index))
            return static_cast<qint64>(lua_tointeger(L, index));
        return lua_tonumber(L, index);
    case LUA_TSTRING:
        return QString::fromUtf8(lua_tostring(L, index));
    case LUA_TTABLE: {
        if (depth > kMaxDepth)
            luaL_error(L, "table nested too deeply");
        // A sequence 1..n is an array; anything else an object with string keys.
        const lua_Integer length = static_cast<lua_Integer>(lua_rawlen(L, index));
        lua_Integer count = 0;
        bool stringKeys = true;
        lua_pushnil(L);
        while (lua_next(L, index)) {
            ++count;
            stringKeys = stringKeys && lua_type(L, -2) == LUA_TSTRING;
            lua_pop(L, 1);
        }
        if (length > 0 && count == length) {
            QJsonArray array;
            for (lua_Integer i = 1; i <= length; ++i) {
                lua_rawgeti(L, index, i);
                array.append(toJson(L, -1, depth + 1));
                lua_pop(L, 1);
            }
            return array;
        }
        if (!stringKeys)
            luaL_error(L, "tables must be lists or have string keys");
        QJsonObject object;
        lua_pushnil(L);
        while (lua_next(L, index)) {
            object.insert(QString::fromUtf8(lua_tostring(L, -2)), toJson(L, -1, depth + 1));
            lua_pop(L, 1);
        }
        return object;
    }
    default:
        luaL_error(L, "can't store a %s", luaL_typename(L, index));
        return {};
    }
}

void pushJson(lua_State *L, const QJsonValue &value)
{
    luaL_checkstack(L, 3, "value nested too deeply");
    switch (value.type()) {
    case QJsonValue::Bool:
        lua_pushboolean(L, value.toBool());
        break;
    case QJsonValue::Double: {
        const double d = value.toDouble();
        double whole;
        if (std::modf(d, &whole) == 0.0 && std::abs(d) < 9007199254740992.0)
            lua_pushinteger(L, static_cast<lua_Integer>(d));
        else
            lua_pushnumber(L, d);
        break;
    }
    case QJsonValue::String:
        lua_pushstring(L, value.toString().toUtf8().constData());
        break;
    case QJsonValue::Array: {
        const QJsonArray array = value.toArray();
        lua_createtable(L, static_cast<int>(array.size()), 0);
        for (qsizetype i = 0; i < array.size(); ++i) {
            pushJson(L, array.at(i));
            lua_rawseti(L, -2, i + 1);
        }
        break;
    }
    case QJsonValue::Object: {
        const QJsonObject object = value.toObject();
        lua_createtable(L, 0, static_cast<int>(object.size()));
        for (auto it = object.begin(); it != object.end(); ++it) {
            pushJson(L, it.value());
            lua_setfield(L, -2, it.key().toUtf8().constData());
        }
        break;
    }
    default:
        lua_pushnil(L);
    }
}

// --- musica.settings ------------------------------------------------------------

const char *settingsKey(lua_State *L)
{
    const char *key = luaL_checkstring(L, 1);
    luaL_argcheck(L, *key != '\0', 1, "empty key");
    return key;
}

int settingsGet(lua_State *L)
{
    const QJsonValue stored = PluginsApi::loadSetting(pluginOf(L).id, QString::fromUtf8(settingsKey(L)));
    if (stored.isUndefined()) {
        lua_settop(L, 2); // the default, or nil
        return 1;
    }
    pushJson(L, stored);
    return 1;
}

int settingsSet(lua_State *L)
{
    const QString key = QString::fromUtf8(settingsKey(L));
    PluginsApi::saveSetting(pluginOf(L).id, key, lua_isnoneornil(L, 2) ? QJsonValue() : toJson(L, 2, 0));
    return 0;
}

// --- Qt values → Lua -------------------------------------------------------------

void pushVariant(lua_State *L, const QVariant &value)
{
    luaL_checkstack(L, 3, "value nested too deeply");
    switch (value.typeId()) {
    case QMetaType::UnknownType:
    case QMetaType::Nullptr:
        lua_pushnil(L);
        break;
    case QMetaType::Bool:
        lua_pushboolean(L, value.toBool());
        break;
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        lua_pushinteger(L, value.toLongLong());
        break;
    case QMetaType::Float:
    case QMetaType::Double:
        lua_pushnumber(L, value.toDouble());
        break;
    case QMetaType::QVariantMap: {
        const QVariantMap map = value.toMap();
        lua_createtable(L, 0, static_cast<int>(map.size()));
        for (auto it = map.begin(); it != map.end(); ++it) {
            pushVariant(L, it.value());
            lua_setfield(L, -2, it.key().toUtf8().constData());
        }
        break;
    }
    case QMetaType::QVariantList:
    case QMetaType::QStringList: {
        const QVariantList list = value.toList();
        lua_createtable(L, static_cast<int>(list.size()), 0);
        for (qsizetype i = 0; i < list.size(); ++i) {
            pushVariant(L, list.at(i));
            lua_rawseti(L, -2, i + 1);
        }
        break;
    }
    case QMetaType::QByteArray: {
        const QByteArray bytes = value.toByteArray();
        lua_pushlstring(L, bytes.constData(), static_cast<size_t>(bytes.size()));
        break;
    }
    default:
        lua_pushstring(L, value.toString().toUtf8().constData());
    }
}

// --- musica.player ----------------------------------------------------------------

Player &player(lua_State *L)
{
    return *pluginOf(L).host->player();
}

int playerCurrent(lua_State *L)
{
    pushVariant(L, pluginOf(L).host->currentTrack());
    return 1;
}

int playerState(lua_State *L)
{
    lua_pushstring(L, pluginOf(L).host->playbackState().toUtf8().constData());
    return 1;
}

int playerPosition(lua_State *L)
{
    lua_pushinteger(L, player(L).hasTrack() ? player(L).position() : 0);
    return 1;
}

int playerPlay(lua_State *L)
{
    if (player(L).hasTrack() && !player(L).isPlaying())
        player(L).toggle();
    return 0;
}

int playerPause(lua_State *L)
{
    if (player(L).isPlaying())
        player(L).toggle();
    return 0;
}

int playerToggle(lua_State *L)
{
    player(L).toggle();
    return 0;
}

int playerNext(lua_State *L)
{
    player(L).next();
    return 0;
}

int playerPrevious(lua_State *L)
{
    player(L).previous();
    return 0;
}

int playerSeek(lua_State *L)
{
    const lua_Integer ms = std::max<lua_Integer>(0, luaL_checkinteger(L, 1));
    if (player(L).hasTrack())
        player(L).seekBy(ms - player(L).position());
    return 0;
}

int playerVolume(lua_State *L)
{
    lua_pushnumber(L, player(L).volume());
    return 1;
}

int playerSetVolume(lua_State *L)
{
    player(L).setVolume(std::clamp(luaL_checknumber(L, 1), 0.0, 1.0));
    return 0;
}

constexpr lua_Integer kMaxPaths = 10000; // songs in one call

// Library songs at `index` (an array of paths), as queue entries for Player.
QVariantList queueEntries(lua_State *L, int index)
{
    luaL_checktype(L, index, LUA_TTABLE);
    const lua_Integer count = luaL_len(L, index);
    if (count > kMaxPaths)
        luaL_error(L, "at most %d songs at once", int(kMaxPaths));
    QVariantList entries;
    const Library &library = *pluginOf(L).host->library();
    for (lua_Integer i = 1; i <= count; ++i) {
        lua_geti(L, index, i);
        if (lua_type(L, -1) != LUA_TSTRING)
            luaL_error(L, "song %d: expected a path (a string)", int(i));
        const QVariantMap t = library.track(QString::fromUtf8(lua_tostring(L, -1)));
        lua_pop(L, 1);
        if (t.isEmpty())
            continue; // not in the library
        const QString cover = t.value(QStringLiteral("cover")).toString();
        entries.append(QVariantMap{{QStringLiteral("path"), t.value(QStringLiteral("path"))},
                                   {QStringLiteral("title"), t.value(QStringLiteral("title"))},
                                   {QStringLiteral("artist"), t.value(QStringLiteral("artist"))},
                                   {QStringLiteral("album"), t.value(QStringLiteral("album"))},
                                   {QStringLiteral("durationMs"), t.value(QStringLiteral("duration"))},
                                   {QStringLiteral("trackNo"), t.value(QStringLiteral("trackNo"))},
                                   {QStringLiteral("cover"), cover.isEmpty() ? QUrl() : QUrl(cover)}});
    }
    return entries;
}

// enqueue(paths [, { next = true }]): adds library songs to the queue, at the
// end or after the current song. Returns how many were added.
int playerEnqueue(lua_State *L)
{
    bool next = false;
    if (!lua_isnoneornil(L, 2)) {
        luaL_checktype(L, 2, LUA_TTABLE);
        lua_getfield(L, 2, "next");
        next = lua_toboolean(L, -1);
        lua_pop(L, 1);
    }
    const QVariantList entries = queueEntries(L, 1);
    if (next)
        player(L).playNext(entries);
    else
        player(L).addToQueue(entries);
    lua_pushinteger(L, entries.size());
    return 1;
}

// --- musica.library ---------------------------------------------------------------

void requirePermission(lua_State *L, const char *permission);

int libraryAlbums(lua_State *L)
{
    pushVariant(L, pluginOf(L).host->library()->albumList());
    return 1;
}

// album(key): the album and its songs, or nil.
int libraryAlbum(lua_State *L)
{
    const QVariantMap a = pluginOf(L).host->library()->albumDetails(QString::fromUtf8(luaL_checkstring(L, 1)));
    if (a.isEmpty()) {
        lua_pushnil(L);
        return 1;
    }
    QVariantList tracks;
    for (const QVariant &v : a.value(QStringLiteral("tracks")).toList()) {
        const QVariantMap t = v.toMap();
        tracks.append(QVariantMap{{QStringLiteral("path"), t.value(QStringLiteral("path"))},
                                  {QStringLiteral("title"), t.value(QStringLiteral("title"))},
                                  {QStringLiteral("artist"), t.value(QStringLiteral("artist"))},
                                  {QStringLiteral("album"), t.value(QStringLiteral("album"))},
                                  {QStringLiteral("duration"), t.value(QStringLiteral("durationMs"))},
                                  {QStringLiteral("trackNo"), t.value(QStringLiteral("trackNo")).toInt()}});
    }
    pushVariant(L, QVariantMap{{QStringLiteral("key"), a.value(QStringLiteral("key"))},
                               {QStringLiteral("title"), a.value(QStringLiteral("title"))},
                               {QStringLiteral("artist"), a.value(QStringLiteral("artist"))},
                               {QStringLiteral("cover"), a.value(QStringLiteral("cover")).toUrl().toString()},
                               {QStringLiteral("single"), a.value(QStringLiteral("isSingle"))},
                               {QStringLiteral("duration"), a.value(QStringLiteral("totalMs"))},
                               {QStringLiteral("tracks"), tracks}});
    return 1;
}

int libraryTrack(lua_State *L)
{
    const QVariantMap t = pluginOf(L).host->library()->track(QString::fromUtf8(luaL_checkstring(L, 1)));
    if (t.isEmpty())
        lua_pushnil(L);
    else
        pushVariant(L, t);
    return 1;
}

// Expected failures (no such song or album) return nil and a message.
int changeResult(lua_State *L, const QString &error)
{
    if (error.isEmpty()) {
        lua_pushboolean(L, 1);
        return 1;
    }
    lua_pushnil(L);
    lua_pushstring(L, error.toUtf8().constData());
    return 2;
}

// setTags(path, { title, artist, album, albumArtist }); nil = the file's tags.
int librarySetTags(lua_State *L)
{
    Plugin &p = pluginOf(L);
    requirePermission(L, "library");
    const QString path = QString::fromUtf8(luaL_checkstring(L, 1));
    QVariantMap tags;
    if (!lua_isnoneornil(L, 2)) {
        luaL_checktype(L, 2, LUA_TTABLE);
        static const char *const kTags[] = {"title", "artist", "album", "albumArtist"};
        lua_pushnil(L);
        while (lua_next(L, 2)) {
            if (lua_type(L, -2) != LUA_TSTRING
                || std::none_of(std::begin(kTags), std::end(kTags),
                                [L](const char *t) { return std::strcmp(t, lua_tostring(L, -2)) == 0; }))
                luaL_error(L, "setTags: unknown tag (use title, artist, album, albumArtist)");
            if (lua_type(L, -1) != LUA_TSTRING)
                luaL_error(L, "setTags: \"%s\" must be a string", lua_tostring(L, -2));
            const QString value = QString::fromUtf8(lua_tostring(L, -1)).trimmed();
            const QString key = QString::fromUtf8(lua_tostring(L, -2));
            if (value.size() > 1000)
                luaL_error(L, "setTags: \"%s\" is too long", lua_tostring(L, -2));
            if (value.isEmpty() && key != QLatin1String("album"))
                luaL_error(L, "setTags: \"%s\" can't be empty", lua_tostring(L, -2));
            tags.insert(key, value);
            lua_pop(L, 1);
        }
        if (tags.isEmpty())
            luaL_error(L, "setTags: no tags given (nil goes back to the file's tags)");
    }
    return changeResult(L, p.host->library()->setTags(p.id, path, tags));
}

constexpr size_t kMaxCover = 16 * 1024 * 1024;

// setCover(albumKey, imageBytes); nil = the album's own cover.
int librarySetCover(lua_State *L)
{
    Plugin &p = pluginOf(L);
    requirePermission(L, "library");
    const QString key = QString::fromUtf8(luaL_checkstring(L, 1));
    QByteArray image;
    if (!lua_isnoneornil(L, 2)) {
        size_t size = 0;
        const char *bytes = luaL_checklstring(L, 2, &size);
        if (size == 0)
            luaL_error(L, "setCover: the image is empty (nil goes back to the album's own cover)");
        if (size > kMaxCover)
            luaL_error(L, "setCover: images can be 16 MB at most");
        image = QByteArray(bytes, qsizetype(size));
    }
    return changeResult(L, p.host->library()->setCover(p.id, key, image));
}

// playlist(name, paths): creates the plugin's playlist, or replaces its songs.
int libraryPlaylist(lua_State *L)
{
    Plugin &p = pluginOf(L);
    requirePermission(L, "library");
    const QString name = QString::fromUtf8(luaL_checkstring(L, 1));
    luaL_checktype(L, 2, LUA_TTABLE);
    const lua_Integer count = luaL_len(L, 2);
    if (count > kMaxPaths)
        luaL_error(L, "at most %d songs in a playlist", int(kMaxPaths));
    QStringList paths;
    const Library &library = *p.host->library();
    for (lua_Integer i = 1; i <= count; ++i) {
        lua_geti(L, 2, i);
        if (lua_type(L, -1) != LUA_TSTRING)
            luaL_error(L, "song %d: expected a path (a string)", int(i));
        const QString path = QString::fromUtf8(lua_tostring(L, -1));
        lua_pop(L, 1);
        if (!library.track(path).isEmpty()) // library songs only
            paths.append(path);
    }
    return changeResult(L, p.host->playlists()->writeForPlugin(p.id, name, paths));
}

int libraryRemovePlaylist(lua_State *L)
{
    Plugin &p = pluginOf(L);
    requirePermission(L, "library");
    return changeResult(L, p.host->playlists()->removeForPlugin(p.id, QString::fromUtf8(luaL_checkstring(L, 1))));
}

// --- musica.audio (permission "audio") ------------------------------------------------

Effect &effectOf(lua_State *L)
{
    Plugin &p = pluginOf(L);
    requirePermission(L, "audio");
    if (!p.effect)
        luaL_error(L, "this plugin has no effect.lua");
    return *p.effect;
}

// set(key, value): a number, boolean or string the effect sees in `params`; nil removes it.
int audioSet(lua_State *L)
{
    Effect &e = effectOf(L);
    const QString key = QString::fromUtf8(luaL_checkstring(L, 1));
    QVariant value;
    switch (lua_type(L, 2)) {
    case LUA_TNONE:
    case LUA_TNIL: break;
    case LUA_TBOOLEAN: value = bool(lua_toboolean(L, 2)); break;
    case LUA_TNUMBER:
        value = lua_isinteger(L, 2) ? QVariant(qlonglong(lua_tointeger(L, 2))) : QVariant(lua_tonumber(L, 2));
        break;
    case LUA_TSTRING: value = QString::fromUtf8(lua_tostring(L, 2)); break;
    default: luaL_error(L, "audio.set: values can be numbers, booleans or strings");
    }
    PluginsApi::setEffectParam(e, key, value);
    return 0;
}

int audioGet(lua_State *L)
{
    Effect &e = effectOf(L);
    const QVariant value = PluginsApi::effectParam(e, QString::fromUtf8(luaL_checkstring(L, 1)));
    if (value.isValid())
        pushVariant(L, value);
    else
        lua_pushnil(L);
    return 1;
}

// reset(): drops every tag and cover change the plugin made.
int libraryReset(lua_State *L)
{
    Plugin &p = pluginOf(L);
    requirePermission(L, "library");
    p.host->library()->dropChanges(p.id);
    return 0;
}

// --- musica.json --------------------------------------------------------------------

int jsonEncode(lua_State *L)
{
    luaL_checkany(L, 1);
    const QJsonValue value = toJson(L, 1, 0);
    const QByteArray text = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    const QByteArray inner = text.mid(1, text.size() - 2); // without [ ]
    lua_pushlstring(L, inner.constData(), static_cast<size_t>(inner.size()));
    return 1;
}

// Returns the value, or nil and a message when the text isn't JSON.
int jsonDecode(lua_State *L)
{
    size_t length = 0;
    const char *text = luaL_checklstring(L, 1, &length);
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson("[" + QByteArray(text, static_cast<qsizetype>(length)) + "]", &error);
    if (error.error != QJsonParseError::NoError || doc.array().size() != 1) {
        lua_pushnil(L);
        lua_pushstring(L, error.error != QJsonParseError::NoError ? error.errorString().toUtf8().constData()
                                                                  : "not a single JSON value");
        return 2;
    }
    pushJson(L, doc.array().at(0));
    return 1;
}

// --- musica.http (permission "network") ----------------------------------------------

void requirePermission(lua_State *L, const char *permission)
{
    if (!pluginOf(L).permissions.contains(QLatin1String(permission)))
        luaL_error(L, "this needs the \"%s\" permission in plugin.json", permission);
}

QString fieldString(lua_State *L, int table, const char *key, const QString &fallback = {})
{
    lua_getfield(L, table, key);
    const QString value = lua_isnil(L, -1) ? fallback : QString::fromUtf8(luaL_checkstring(L, -1));
    lua_pop(L, 1);
    return value;
}

// Sends a request; `callback` gets { status, ok, headers, body, error }.
// Arguments: a table { url, method, headers, body, timeout } at 1, the
// callback at 2.
int sendRequest(lua_State *L)
{
    Plugin &p = pluginOf(L);
    requirePermission(L, "network");
    luaL_checktype(L, 1, LUA_TTABLE);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    if (p.requests >= kMaxRequests)
        return luaL_error(L, "too many requests at once (%d at most)", kMaxRequests);

    const QUrl url(fieldString(L, 1, "url"));
    if (!url.isValid() || (url.scheme() != QLatin1String("https") && url.scheme() != QLatin1String("http")))
        return luaL_error(L, "url must be an http:// or https:// address");
    const QByteArray method = fieldString(L, 1, "method", QStringLiteral("GET")).toUpper().toUtf8();
    size_t bodyLength = 0;
    lua_getfield(L, 1, "body");
    const char *bodyText = lua_isnil(L, -1) ? "" : luaL_checklstring(L, -1, &bodyLength);
    const QByteArray body(bodyText, static_cast<qsizetype>(bodyLength));
    lua_pop(L, 1);
    lua_getfield(L, 1, "timeout");
    const lua_Integer timeout = lua_isnil(L, -1) ? kDefaultTimeout : luaL_checkinteger(L, -1);
    lua_pop(L, 1);

    QNetworkRequest request(url);
    request.setTransferTimeout(static_cast<int>(std::clamp<lua_Integer>(timeout, 1000, 120 * 1000)));
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Musica/%1 (plugin %2)").arg(QCoreApplication::applicationVersion(), p.id));
    if (lua_getfield(L, 1, "headers") == LUA_TTABLE) {
        const int headers = lua_gettop(L);
        lua_pushnil(L);
        while (lua_next(L, headers)) {
            request.setRawHeader(QByteArray(luaL_checkstring(L, -2)), QByteArray(luaL_tolstring(L, -1, nullptr)));
            lua_pop(L, 2);
        }
    }
    lua_pop(L, 1);

    lua_pushvalue(L, 2);
    const int ref = luaL_ref(L, LUA_REGISTRYINDEX);

    QNetworkReply *reply = p.host->network()->sendCustomRequest(request, method, body);
    reply->setParent(p.context.get()); // stopping the plugin cancels it
    ++p.requests;
    Plugin *plugin = &p;
    QObject::connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 received, qint64) {
        if (received > kMaxResponse) {
            reply->setProperty("tooBig", true);
            reply->abort();
        }
    });
    QObject::connect(reply, &QNetworkReply::finished, reply, [plugin, reply, ref] {
        reply->deleteLater();
        --plugin->requests;
        if (!usable(*plugin))
            return;
        QVariantMap headers;
        for (const auto &[name, value] : reply->rawHeaderPairs())
            headers.insert(QString::fromUtf8(name).toLower(), QString::fromUtf8(value));
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QVariantMap response{{QStringLiteral("status"), status},
                             {QStringLiteral("ok"), status >= 200 && status < 300},
                             {QStringLiteral("headers"), headers},
                             {QStringLiteral("body"), reply->readAll()}};
        if (reply->property("tooBig").toBool())
            response.insert(QStringLiteral("error"), QStringLiteral("response too big (16 MB at most)"));
        else if (reply->error() != QNetworkReply::NoError && status == 0)
            response.insert(QStringLiteral("error"), reply->errorString());
        const QVariant arg(response);
        lua_pushcfunction(plugin->L, callRef);
        lua_pushinteger(plugin->L, ref);
        lua_pushboolean(plugin->L, 1);
        lua_pushlightuserdata(plugin->L, const_cast<QVariant *>(&arg));
        call(*plugin, 3);
    });
    return 0;
}

int httpRequest(lua_State *L)
{
    return sendRequest(L);
}

// musica.http.get(url, callback)
int httpGet(lua_State *L)
{
    const char *url = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    lua_createtable(L, 0, 1);
    lua_pushstring(L, url);
    lua_setfield(L, -2, "url");
    lua_replace(L, 1);
    return sendRequest(L);
}

// --- musica.ui ------------------------------------------------------------------------

int uiToast(lua_State *L)
{
    const Plugin &p = pluginOf(L);
    p.host->showToast(p, QString::fromUtf8(luaL_checkstring(L, 1)));
    return 0;
}

// Widgets: Lua tables turned into maps for ui/PluginUi.qml. Functions become
// callback ids (Plugin::callbacks) that QML passes back to Plugins::invoke().
const QStringList kWidgetTypes = {QStringLiteral("text"), QStringLiteral("divider"), QStringLiteral("image"), QStringLiteral("button"),
                                  QStringLiteral("toggle"), QStringLiteral("slider"), QStringLiteral("field"),
                                  QStringLiteral("dropdown"), QStringLiteral("list"), QStringLiteral("row"),
                                  QStringLiteral("column")};
const QStringList kInputTypes = {QStringLiteral("toggle"), QStringLiteral("slider"), QStringLiteral("field"),
                                 QStringLiteral("dropdown")};
constexpr int kMaxWidgets = 2000; // per tree
constexpr int kMaxPanels = 8;     // per plugin

struct Build
{
    Plugin &p;
    QString owner; ///< "settings" or "panel:<id>"
    int count = 0;
};

// Frees what a tree of widgets held: its callbacks, ids and state.
void releaseOwner(lua_State *L, Plugin &p, const QString &owner)
{
    for (auto it = p.callbacks.begin(); it != p.callbacks.end();) {
        if (it->owner == owner) {
            luaL_unref(L, LUA_REGISTRYINDEX, it->ref);
            it = p.callbacks.erase(it);
        } else {
            ++it;
        }
    }
    for (auto it = p.widgetIds.begin(); it != p.widgetIds.end();) {
        if (it.value() == owner) {
            p.uiState.remove(it.key());
            it = p.widgetIds.erase(it);
        } else {
            ++it;
        }
    }
}

// An image: an http(s) URL (needs "network"), or a file in the plugin's folder.
QString imageUrl(lua_State *L, const Plugin &p, const QString &source)
{
    if (source.isEmpty())
        return {};
    if (source.startsWith(QLatin1String("https://")) || source.startsWith(QLatin1String("http://"))) {
        if (!p.permissions.contains(QLatin1String("network")))
            luaL_error(L, "images from the internet need the \"network\" permission");
        return source;
    }
    static const QRegularExpression file(QStringLiteral("^[A-Za-z0-9_][A-Za-z0-9_ ./-]*$"));
    if (!file.match(source).hasMatch() || source.contains(QLatin1String("..")))
        luaL_error(L, "image '%s' must be a file in the plugin's folder or an http(s) URL", qUtf8Printable(source));
    return PluginsApi::fileUrl(p.dir + QLatin1Char('/') + source);
}

int addCallback(lua_State *L, int function, Build &b, const QString &key, bool change)
{
    Plugin::Callback cb;
    cb.key = key;
    cb.owner = b.owner;
    cb.change = change;
    if (function) {
        lua_pushvalue(L, function);
        cb.ref = luaL_ref(L, LUA_REGISTRYINDEX);
    }
    const int id = b.p.nextCallback++;
    b.p.callbacks.insert(id, cb);
    return id;
}

// One property of a widget (value at the top of the stack).
QVariant widgetProperty(lua_State *L, const QString &name, Build &b, const QString &key)
{
    const int value = lua_gettop(L);
    if (lua_isfunction(L, value)) {
        if (!name.startsWith(QLatin1String("on")))
            luaL_error(L, "only on... properties (onClick, onChange) can be functions, not '%s'", qUtf8Printable(name));
        return addCallback(L, value, b, key, name == QLatin1String("onChange"));
    }
    if (name == QLatin1String("image") || name == QLatin1String("source"))
        return imageUrl(L, b.p, QString::fromUtf8(luaL_checkstring(L, value)));
    if (name == QLatin1String("items")) { // list: { title, subtitle, image }
        luaL_checktype(L, value, LUA_TTABLE);
        QVariantList items;
        for (lua_Integer i = 1, n = static_cast<lua_Integer>(lua_rawlen(L, value)); i <= n; ++i) {
            lua_rawgeti(L, value, i);
            luaL_checktype(L, -1, LUA_TTABLE);
            QVariantMap item;
            for (const char *field : {"title", "subtitle"}) {
                lua_getfield(L, -1, field);
                item.insert(QString::fromUtf8(field), lua_isnil(L, -1) ? QString() : QString::fromUtf8(luaL_tolstring(L, -1, nullptr)));
                lua_pop(L, lua_isnil(L, -1) ? 1 : 2);
            }
            lua_getfield(L, -1, "image");
            item.insert(QStringLiteral("image"), lua_isnil(L, -1) ? QString() : imageUrl(L, b.p, QString::fromUtf8(luaL_checkstring(L, -1))));
            lua_pop(L, 2);
            items.append(item);
        }
        return items;
    }
    if (name == QLatin1String("options")) { // dropdown: "a" or { value = …, label = … }
        luaL_checktype(L, value, LUA_TTABLE);
        QVariantList options;
        for (lua_Integer i = 1, n = static_cast<lua_Integer>(lua_rawlen(L, value)); i <= n; ++i) {
            lua_rawgeti(L, value, i);
            if (lua_istable(L, -1)) {
                lua_getfield(L, -1, "value");
                const QVariant v = toJson(L, -1, 0).toVariant();
                lua_getfield(L, -2, "label");
                const QString label = lua_isnil(L, -1) ? v.toString() : QString::fromUtf8(luaL_checkstring(L, -1));
                lua_pop(L, 2);
                options.append(QVariantMap{{QStringLiteral("value"), v}, {QStringLiteral("label"), label}});
            } else {
                const QVariant v = toJson(L, -1, 0).toVariant();
                options.append(QVariantMap{{QStringLiteral("value"), v}, {QStringLiteral("label"), v.toString()}});
            }
            lua_pop(L, 1);
        }
        return options;
    }
    return toJson(L, value, 1).toVariant();
}

QVariantMap buildWidget(lua_State *L, int index, Build &b, int depth)
{
    index = lua_absindex(L, index);
    if (!lua_istable(L, index))
        luaL_error(L, "a widget must be a table");
    if (++b.count > kMaxWidgets || depth > 32)
        luaL_error(L, "too many widgets (%d at most in one tree)", kMaxWidgets);
    luaL_checkstack(L, 8, "widgets nested too deeply");

    // A table without a type is a column of the widgets in it.
    lua_getfield(L, index, "type");
    const QString type = lua_isnil(L, -1) ? QStringLiteral("column") : QString::fromUtf8(luaL_checkstring(L, -1));
    lua_pop(L, 1);
    if (!kWidgetTypes.contains(type))
        luaL_error(L, "unknown widget type '%s'", qUtf8Printable(type));

    QString key;
    lua_getfield(L, index, "id");
    if (!lua_isnil(L, -1)) {
        key = QString::fromUtf8(luaL_checkstring(L, -1));
        if (key.isEmpty() || key.startsWith(QLatin1Char('_')))
            luaL_error(L, "widget ids can't be empty or start with _");
        if (b.p.widgetIds.contains(key))
            luaL_error(L, "two widgets use the id '%s'", qUtf8Printable(key));
    } else {
        key = QStringLiteral("_%1").arg(b.p.nextWidget++);
    }
    lua_pop(L, 1);
    b.p.widgetIds.insert(key, b.owner);

    QVariantMap widget{{QStringLiteral("type"), type}, {QStringLiteral("key"), key}};
    QString setting;
    lua_pushnil(L);
    while (lua_next(L, index)) {
        if (lua_type(L, -2) == LUA_TSTRING) {
            const QString name = QString::fromUtf8(lua_tostring(L, -2));
            if (name == QLatin1String("setting"))
                setting = QString::fromUtf8(luaL_checkstring(L, -1));
            else if (name != QLatin1String("type") && name != QLatin1String("id"))
                widget.insert(name, widgetProperty(L, name, b, key));
        }
        lua_pop(L, 1);
    }

    // `setting = "key"`: the widget shows that setting and saves changes to it.
    if (!setting.isEmpty()) {
        if (!kInputTypes.contains(type))
            luaL_error(L, "only toggles, sliders, fields and dropdowns can have a setting");
        int id = widget.value(QStringLiteral("onChange")).toInt();
        if (!id) {
            id = addCallback(L, 0, b, key, true);
            widget.insert(QStringLiteral("onChange"), id);
        }
        b.p.callbacks[id].setting = setting;
        const QJsonValue stored = PluginsApi::loadSetting(b.p.id, setting);
        if (!stored.isUndefined())
            widget.insert(QStringLiteral("value"), stored.toVariant());
    }

    if (type == QLatin1String("row") || type == QLatin1String("column")) {
        QVariantList children;
        for (lua_Integer i = 1, n = static_cast<lua_Integer>(lua_rawlen(L, index)); i <= n; ++i) {
            lua_rawgeti(L, index, i);
            children.append(buildWidget(L, -1, b, depth + 1));
            lua_pop(L, 1);
        }
        widget.insert(QStringLiteral("children"), children);
    }
    return widget;
}

// musica.ui.settings(widgets): the plugin's settings in Options › plugins;
// nil removes them.
int uiSettings(lua_State *L)
{
    Plugin &p = pluginOf(L);
    const QString owner = QStringLiteral("settings");
    releaseOwner(L, p, owner);
    if (lua_isnoneornil(L, 1)) {
        p.settingsUi = QVariant();
    } else {
        Build b{p, owner};
        p.settingsUi = buildWidget(L, 1, b, 0);
    }
    p.host->notifyUi(true);
    return 0;
}

// musica.ui.panel{ id = …, title = …, content = { widgets } }: adds or
// replaces a side panel.
int uiPanel(lua_State *L)
{
    Plugin &p = pluginOf(L);
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_getfield(L, 1, "id");
    const QString id = QString::fromUtf8(luaL_checkstring(L, -1));
    lua_getfield(L, 1, "title");
    const QString title = lua_isnil(L, -1) ? p.name : QString::fromUtf8(luaL_checkstring(L, -1));
    lua_getfield(L, 1, "content");
    const int content = lua_gettop(L);
    luaL_argcheck(L, !id.isEmpty() && !id.contains(QLatin1Char('/')), 1, "a panel needs an id without '/'");

    const auto existing = std::find_if(p.panelsUi.begin(), p.panelsUi.end(), [&id](const QVariantMap &panel) {
        return panel.value(QStringLiteral("id")).toString() == id;
    });
    if (existing == p.panelsUi.end() && p.panelsUi.size() >= kMaxPanels)
        return luaL_error(L, "too many panels (%d at most)", kMaxPanels);

    const QString owner = QStringLiteral("panel:") + id;
    releaseOwner(L, p, owner);
    Build b{p, owner};
    const QVariantMap panel{{QStringLiteral("id"), id},
                            {QStringLiteral("title"), title},
                            {QStringLiteral("content"), lua_isnil(L, content) ? QVariantMap() : buildWidget(L, content, b, 0)}};
    const auto again = std::find_if(p.panelsUi.begin(), p.panelsUi.end(), [&id](const QVariantMap &panel) {
        return panel.value(QStringLiteral("id")).toString() == id;
    });
    if (again != p.panelsUi.end())
        *again = panel;
    else
        p.panelsUi.append(panel);
    p.host->notifyUi(true);
    return 0;
}

int uiRemovePanel(lua_State *L)
{
    Plugin &p = pluginOf(L);
    const QString id = QString::fromUtf8(luaL_checkstring(L, 1));
    releaseOwner(L, p, QStringLiteral("panel:") + id);
    p.panelsUi.removeIf([&id](const QVariantMap &panel) { return panel.value(QStringLiteral("id")).toString() == id; });
    p.host->notifyUi(true);
    return 0;
}

// musica.ui.update(id, { property = value, … }): changes a widget.
int uiUpdate(lua_State *L)
{
    Plugin &p = pluginOf(L);
    const QString id = QString::fromUtf8(luaL_checkstring(L, 1));
    luaL_checktype(L, 2, LUA_TTABLE);
    if (!p.widgetIds.contains(id))
        return luaL_error(L, "no widget has the id '%s'", qUtf8Printable(id));
    Build b{p, p.widgetIds.value(id)};
    QVariantMap state = p.uiState.value(id).toMap();
    lua_pushnil(L);
    while (lua_next(L, 2)) {
        if (lua_type(L, -2) == LUA_TSTRING) {
            const QString name = QString::fromUtf8(lua_tostring(L, -2));
            if (name == QLatin1String("type") || name == QLatin1String("id") || name == QLatin1String("setting")
                || name == QLatin1String("children"))
                luaL_error(L, "'%s' can't be changed with update", qUtf8Printable(name));
            state.insert(name, widgetProperty(L, name, b, id));
        }
        lua_pop(L, 1);
    }
    p.uiState.insert(id, state);
    p.host->notifyUi(false);
    return 0;
}

// --- The state ----------------------------------------------------------------

// Opens the sandboxed libraries and the musica table (run through call()).
int openState(lua_State *L)
{
    // Standard libraries, without io, package, debug and most of os.
    luaL_requiref(L, LUA_GNAME, luaopen_base, 1);
    lua_pop(L, 1);
    luaL_requiref(L, LUA_COLIBNAME, luaopen_coroutine, 1);
    guard(L, -1, "resume");
    lua_pop(L, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1);
    lua_pop(L, 4);
    luaL_requiref(L, LUA_OSLIBNAME, luaopen_os, 0);
    lua_createtable(L, 0, 4);
    for (const char *keep : {"time", "clock", "date", "difftime"}) {
        lua_getfield(L, -2, keep);
        lua_setfield(L, -2, keep);
    }
    lua_setglobal(L, LUA_OSLIBNAME);
    lua_pop(L, 1);

    lua_pushglobaltable(L);
    const int g = lua_gettop(L);
    lua_pushnil(L);
    lua_setfield(L, g, "dofile");
    lua_pushnil(L);
    lua_setfield(L, g, "loadfile");
    lua_getfield(L, g, "load");
    lua_pushcclosure(L, loadText, 1);
    lua_setfield(L, g, "load");
    guard(L, g, "pcall");
    guard(L, g, "xpcall");
    lua_pushcfunction(L, require);
    lua_setfield(L, g, "require");
    lua_pushcfunction(L, log);
    lua_setfield(L, g, "print");

    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, kEventsKey);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, kLoadedKey);

    luaL_newmetatable(L, kTimerType);
    lua_newtable(L);
    static const luaL_Reg timerMethods[] = {{"stop", timerStop}, {"active", timerActive}, {nullptr, nullptr}};
    luaL_setfuncs(L, timerMethods, 0);
    lua_setfield(L, -2, "__index");
    lua_pushliteral(L, "musica.timer");
    lua_setfield(L, -2, "__name");
    lua_pop(L, 1);

    // musica
    const Plugin &p = pluginOf(L);
    lua_newtable(L);
    static const luaL_Reg top[] = {{"log", log}, {"on", on}, {nullptr, nullptr}};
    luaL_setfuncs(L, top, 0);
    lua_pushstring(L, p.id.toUtf8().constData());
    lua_setfield(L, -2, "id");
    lua_pushstring(L, QCoreApplication::applicationVersion().toUtf8().constData());
    lua_setfield(L, -2, "version");
    lua_pushinteger(L, Plugins::kApiVersion);
    lua_setfield(L, -2, "api");

    lua_newtable(L);
    static const luaL_Reg timer[] = {{"after", timerAfter}, {"every", timerEvery}, {nullptr, nullptr}};
    luaL_setfuncs(L, timer, 0);
    lua_setfield(L, -2, "timer");

    lua_newtable(L);
    static const luaL_Reg settings[] = {{"get", settingsGet}, {"set", settingsSet}, {nullptr, nullptr}};
    luaL_setfuncs(L, settings, 0);
    lua_setfield(L, -2, "settings");

    lua_newtable(L);
    static const luaL_Reg playerFunctions[] = {
        {"current", playerCurrent}, {"state", playerState}, {"position", playerPosition},
        {"play", playerPlay}, {"pause", playerPause}, {"toggle", playerToggle},
        {"next", playerNext}, {"previous", playerPrevious}, {"seek", playerSeek},
        {"volume", playerVolume}, {"setVolume", playerSetVolume}, {"enqueue", playerEnqueue},
        {nullptr, nullptr}};
    luaL_setfuncs(L, playerFunctions, 0);
    lua_setfield(L, -2, "player");

    lua_newtable(L);
    static const luaL_Reg library[] = {
        {"albums", libraryAlbums}, {"album", libraryAlbum}, {"track", libraryTrack},
        {"setTags", librarySetTags}, {"setCover", librarySetCover}, {"reset", libraryReset},
        {"playlist", libraryPlaylist}, {"removePlaylist", libraryRemovePlaylist},
        {nullptr, nullptr}};
    luaL_setfuncs(L, library, 0);
    lua_setfield(L, -2, "library");

    lua_newtable(L);
    static const luaL_Reg audio[] = {{"set", audioSet}, {"get", audioGet}, {nullptr, nullptr}};
    luaL_setfuncs(L, audio, 0);
    lua_setfield(L, -2, "audio");

    lua_newtable(L);
    static const luaL_Reg json[] = {{"encode", jsonEncode}, {"decode", jsonDecode}, {nullptr, nullptr}};
    luaL_setfuncs(L, json, 0);
    lua_setfield(L, -2, "json");

    lua_newtable(L);
    static const luaL_Reg http[] = {{"request", httpRequest}, {"get", httpGet}, {nullptr, nullptr}};
    luaL_setfuncs(L, http, 0);
    lua_setfield(L, -2, "http");

    lua_newtable(L);
    static const luaL_Reg ui[] = {{"toast", uiToast},   {"settings", uiSettings}, {"panel", uiPanel},
                                  {"removePanel", uiRemovePanel}, {"update", uiUpdate}, {nullptr, nullptr}};
    luaL_setfuncs(L, ui, 0);
    lua_setfield(L, -2, "ui");

    lua_setfield(L, g, "musica");
    return 0;
}

// Loads and runs main.lua (through call()).
int runMain(lua_State *L)
{
    loadFile(L, QStringLiteral("main.lua"));
    lua_call(L, 0, 0);
    return 0;
}

} // namespace

namespace PluginsApi {

bool start(Plugins::Plugin &p)
{
    p.memory = 0;
    p.failing = false;
    p.timedOut = false;
    p.depth = 0;
    p.context = std::make_unique<QObject>();
    p.L = lua_newstate(allocate, &p);
    if (!p.L) {
        p.host->fail(p, QString::fromUtf8(kMemoryMessage));
        return false;
    }
    *static_cast<Plugin **>(lua_getextraspace(p.L)) = &p;
    lua_sethook(p.L, timeHook, LUA_MASKCOUNT, kHookEvery);

    lua_pushcfunction(p.L, openState);
    if (!call(p, 0))
        return false;
    // The audio effect first, so main.lua can set its parameters.
    if (QFile::exists(p.dir + QStringLiteral("/effect.lua"))) {
        QString error;
        if (!p.permissions.contains(QLatin1String("audio")))
            error = QStringLiteral("effect.lua needs the \"audio\" permission in plugin.json");
        else
            p.effect = startEffect(p, &error);
        if (!p.effect) {
            p.host->fail(p, error);
            return false;
        }
    }
    lua_pushcfunction(p.L, runMain);
    const bool ok = call(p, 0);
    if (ok && p.effect)
        p.host->updateEffects();
    return ok;
}

void stop(Plugins::Plugin &p, bool graceful)
{
    if (!p.L)
        return;
    if (graceful && usable(p))
        emitEvent(p, "shutdown", {});
    p.timers.clear();
    p.timerRefs.clear();
    // Cancels its HTTP requests without calling back, then deletes them and
    // the timers.
    for (QNetworkReply *reply : p.context->findChildren<QNetworkReply *>()) {
        QObject::disconnect(reply, nullptr, nullptr, nullptr);
        reply->abort();
    }
    p.requests = 0;
    p.context.reset();
    // Closing runs the plugin's __gc metamethods: they get the time limit too
    // (errors in them are dropped by Lua).
    p.deadline = Clock::now() + kTimeLimit;
    p.timedOut = false;
    lua_close(p.L);
    p.L = nullptr;
    p.memory = 0;
    if (p.effect) {
        p.effect.reset(); // closed once the decoder thread lets go of it too
        p.host->updateEffects();
    }
}

QString fileUrl(const QString &path)
{
    return path.startsWith(QLatin1Char(':')) ? QStringLiteral("qrc") + path : QUrl::fromLocalFile(path).toString();
}

void callback(Plugins::Plugin &p, int ref, const QVariant &value)
{
    if (!usable(p))
        return;
    lua_pushcfunction(p.L, callRef);
    lua_pushinteger(p.L, ref);
    lua_pushboolean(p.L, 0);
    lua_pushlightuserdata(p.L, value.isValid() ? const_cast<QVariant *>(&value) : nullptr);
    call(p, 3);
}

// Stored as JSON text, so numbers, booleans and tables come back as they
// went in (the INI file would turn them all into strings).
QJsonValue loadSetting(const QString &pluginId, const QString &key)
{
    const QVariant stored = Settings().value(QStringLiteral("plugins/%1/%2").arg(pluginId, key));
    if (!stored.isValid())
        return QJsonValue(QJsonValue::Undefined);
    const QJsonDocument doc = QJsonDocument::fromJson("[" + stored.toString().toUtf8() + "]");
    return doc.isArray() && doc.array().size() == 1 ? doc.array().at(0) : QJsonValue(QJsonValue::Undefined);
}

void saveSetting(const QString &pluginId, const QString &key, const QJsonValue &value)
{
    const QString settingsKey = QStringLiteral("plugins/%1/%2").arg(pluginId, key);
    if (value.isUndefined() || value.isNull()) {
        Settings().remove(settingsKey);
        return;
    }
    const QByteArray text = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    Settings().setValue(settingsKey, QString::fromUtf8(text.mid(1, text.size() - 2))); // without [ ]
}

void emitEvent(Plugins::Plugin &p, const char *event, const QVariantList &args)
{
    if (!usable(p))
        return;
    lua_pushcfunction(p.L, ::emitEvent);
    lua_pushlightuserdata(p.L, const_cast<char *>(event));
    lua_pushlightuserdata(p.L, const_cast<QVariantList *>(&args));
    call(p, 2);
}

} // namespace PluginsApi
