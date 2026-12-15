#include "app/Plugins.h"

#include "app/Catalog.h"
#include "app/Paths.h"
#include "audio/Player.h"
#include "library/Library.h"

#include <QCollator>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QRegularExpression>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>

namespace {

const QString kManifest = QStringLiteral("plugin.json");
const QString kBuiltInDir = QStringLiteral(":/qt/qml/Musica/plugins"); // plugins/ in the repo
const QString kMain = QStringLiteral("main.lua");
const QString kEnabledKey = QStringLiteral("plugins/enabled");
const QStringList kPermissions = {QStringLiteral("network"), QStringLiteral("library"),
                                  QStringLiteral("audio")};

QJsonObject readManifest(const QString &file, QString *error)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        *error = f.errorString();
        return {};
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (!doc.isObject()) {
        *error = err.error != QJsonParseError::NoError ? err.errorString() : QStringLiteral("not a JSON object");
        return {};
    }
    return doc.object();
}

// Names, sizes and times of every file in the plugin's folder: a change in
// any of them restarts the plugin.
QString fingerprint(const QString &dir)
{
    QStringList parts;
    QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo info = it.nextFileInfo();
        parts.append(info.filePath() + QLatin1Char('|') + QString::number(info.size()) + QLatin1Char('|')
                     + QString::number(info.lastModified().toMSecsSinceEpoch()));
    }
    parts.sort();
    return parts.join(QLatin1Char('\n'));
}

// Copies folder `from` to `to` (which must not exist yet). Symlinks are left
// out, so nothing outside the plugin comes along.
bool copyFolder(const QString &from, const QString &to)
{
    if (!QDir().mkpath(to))
        return false;
    QDirIterator it(from, QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
                    QDirIterator::Subdirectories);
    const QDir source(from);
    while (it.hasNext()) {
        const QFileInfo info = it.nextFileInfo();
        if (info.isSymLink())
            continue;
        const QString target = to + QLatin1Char('/') + source.relativeFilePath(info.filePath());
        if (info.isDir() ? !QDir().mkpath(target) : !QFile::copy(info.filePath(), target))
            return false;
    }
    return true;
}

} // namespace

Plugins::Plugins(Player *player, Library *library, Playlists *playlists, QObject *parent)
    : QObject(parent), m_player(player), m_library(library), m_playlists(playlists)
{
    QDir().mkpath(folder()); // so it can be watched
    m_enabled = Settings().value(kEnabledKey).toStringList();
    m_rescan.setSingleShot(true);
    m_rescan.setInterval(500);
    connect(&m_rescan, &QTimer::timeout, this, &Plugins::scan);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_rescan, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_rescan, qOverload<>(&QTimer::start));

    // Events for plugins (musica.on).
    connect(m_player, &Player::currentChanged, this, &Plugins::onCurrentChanged);
    connect(m_player, &Player::playingChanged, this, &Plugins::onPlayingChanged);
    connect(m_player, &Player::queueChanged, this, [this] { emitAll("queue"); });
    connect(m_player, &Player::volumeChanged, this, [this] { emitAll("volume", {m_player->volume()}); });
    connect(m_library, &Library::scanningChanged, this, [this] {
        if (!m_library->isScanning())
            emitAll("library");
    });
    m_position.setInterval(1000);
    connect(&m_position, &QTimer::timeout, this, [this] { emitAll("position", {m_player->position()}); });
    scan();
}

QNetworkAccessManager *Plugins::network()
{
    if (!m_network)
        m_network = new QNetworkAccessManager(this);
    return m_network;
}

QVariant Plugins::currentTrack() const
{
    const int index = m_player->currentIndex();
    const QVariantList queue = m_player->queue();
    if (index < 0 || index >= queue.size())
        return {};
    const QVariantMap entry = queue.at(index).toMap();
    qint64 duration = m_player->duration();
    if (duration <= 0)
        duration = entry.value(QStringLiteral("durationMs")).toLongLong();
    return QVariantMap{
        {QStringLiteral("path"), entry.value(QStringLiteral("path")).toString()},
        {QStringLiteral("title"), entry.value(QStringLiteral("title")).toString()},
        {QStringLiteral("artist"), entry.value(QStringLiteral("artist")).toString()},
        {QStringLiteral("album"), entry.value(QStringLiteral("album")).toString()},
        {QStringLiteral("duration"), duration},
        {QStringLiteral("cover"), entry.value(QStringLiteral("cover")).toString()},
    };
}

QString Plugins::playbackState() const
{
    if (!m_player->hasTrack())
        return QStringLiteral("stopped");
    return m_player->isPlaying() ? QStringLiteral("playing") : QStringLiteral("paused");
}

void Plugins::showToast(const Plugin &plugin, const QString &message)
{
    // With the plugin's name, so a plugin can't pass itself off as Musica.
    QString text = message.simplified();
    if (text.size() > 120)
        text = text.left(117) + QStringLiteral("...");
    emit toast(tr("%1: %2").arg(plugin.name, text));
}

void Plugins::emitAll(const char *event, const QVariantList &args)
{
    // Queued: a plugin that changes playback from inside a call (pausing in
    // a "state" handler, say) hears about it afterwards, not in the middle
    // of its own call.
    QMetaObject::invokeMethod(this, [this, event, args] {
        for (const auto &p : m_plugins)
            PluginsApi::emitEvent(*p, event, args);
    }, Qt::QueuedConnection);
}

void Plugins::onCurrentChanged()
{
    // currentChanged also fires for details of the same song (its duration
    // once known) and when shuffle moves it: only a different song, or none,
    // is news.
    const QVariant track = currentTrack();
    const QString key = track.isValid() ? track.toMap().value(QStringLiteral("path")).toString() : QString();
    if (key == m_lastTrack)
        return;
    m_lastTrack = key;
    emitAll("track", {track});
    onPlayingChanged(); // stopping clears the song without a playingChanged
}

void Plugins::onPlayingChanged()
{
    const QString state = playbackState();
    if (state == QLatin1String("playing"))
        m_position.start();
    else
        m_position.stop();
    if (state == m_lastState)
        return;
    m_lastState = state;
    emitAll("state", {state});
}

Plugins::~Plugins()
{
    for (const auto &p : m_plugins)
        stopPlugin(*p);
}

void Plugins::start()
{
    m_started = true;
    for (const auto &p : m_plugins)
        if (m_enabled.contains(p->id) && p->problem.isEmpty())
            startPlugin(*p);
}

QString Plugins::folder() const
{
    return Paths::dataDir() + QStringLiteral("/plugins");
}

QVariantList Plugins::plugins() const
{
    QVariantList list;
    for (const auto &p : m_plugins) {
        list.append(QVariantMap{
            {QStringLiteral("id"), p->id},
            {QStringLiteral("name"), p->name},
            {QStringLiteral("version"), p->version},
            {QStringLiteral("author"), p->author},
            {QStringLiteral("description"), p->description},
            {QStringLiteral("permissions"), p->permissions},
            {QStringLiteral("icon"), p->icon},
            {QStringLiteral("builtIn"), p->builtIn},
            {QStringLiteral("enabled"), p->problem.isEmpty() && m_enabled.contains(p->id)},
            {QStringLiteral("error"), p->problem.isEmpty() ? p->crash : p->problem},
        });
    }
    return list;
}

Plugins::Plugin *Plugins::find(const QString &id)
{
    for (const auto &p : m_plugins)
        if (p->id == id)
            return p.get();
    return nullptr;
}

void Plugins::saveEnabled()
{
    Settings().setValue(kEnabledKey, m_enabled);
}

void Plugins::setEnabled(const QString &id, bool enabled)
{
    Plugin *p = find(id);
    if (!p || !p->problem.isEmpty() || enabled == m_enabled.contains(id))
        return;
    if (enabled) {
        p->crash.clear();
        m_enabled.append(id);
        saveEnabled();
        if (m_started)
            startPlugin(*p);
    } else {
        m_enabled.removeAll(id);
        saveEnabled();
        stopPlugin(*p);
    }
    emit pluginsChanged();
}

QVariantMap Plugins::ui() const
{
    QVariantMap out;
    for (const auto &p : m_plugins) {
        if (!p->L || (!p->settingsUi.isValid() && p->panelsUi.isEmpty()))
            continue;
        QVariantList panels;
        for (const QVariantMap &panel : p->panelsUi)
            panels.append(panel);
        out.insert(p->id, QVariantMap{{QStringLiteral("settings"), p->settingsUi},
                                      {QStringLiteral("panels"), panels}});
    }
    return out;
}

QVariantMap Plugins::uiState() const
{
    QVariantMap out;
    for (const auto &p : m_plugins)
        if (p->L && !p->uiState.isEmpty())
            out.insert(p->id, p->uiState);
    return out;
}

QVariantList Plugins::panels() const
{
    QVariantList out;
    for (const auto &p : m_plugins) {
        if (!p->L)
            continue;
        for (QVariantMap panel : p->panelsUi) {
            panel.insert(QStringLiteral("key"), p->id + QLatin1Char('/') + panel.value(QStringLiteral("id")).toString());
            panel.insert(QStringLiteral("plugin"), p->id);
            panel.insert(QStringLiteral("name"), p->name);
            out.append(panel);
        }
    }
    return out;
}

void Plugins::notifyUi(bool structure)
{
    if (structure)
        emit uiChanged();
    emit uiStateChanged();
}

void Plugins::invoke(const QString &pluginId, int callback, const QVariant &input)
{
    // QML numbers are all doubles: whole ones reach Lua as integers (3, not 3.0).
    QVariant value = input;
    if (value.typeId() == QMetaType::Double) {
        const double d = value.toDouble();
        if (d == std::floor(d) && std::abs(d) < 9007199254740992.0)
            value = static_cast<qlonglong>(d);
    }
    Plugin *p = find(pluginId);
    if (!p || !p->L || p->failing || !p->callbacks.contains(callback))
        return;
    const Plugin::Callback cb = p->callbacks.value(callback); // the call may replace the UI
    if (!cb.setting.isEmpty())
        PluginsApi::saveSetting(p->id, cb.setting, QJsonValue::fromVariant(value));
    if (cb.change) {
        // Kept, so the widget shows it again when the UI is drawn anew.
        QVariantMap state = p->uiState.value(cb.key).toMap();
        state.insert(QStringLiteral("value"), value);
        p->uiState.insert(cb.key, state);
        emit uiStateChanged();
    }
    if (cb.ref != -2) // LUA_NOREF
        PluginsApi::callback(*p, cb.ref, value);
}

void Plugins::startPlugin(Plugin &p)
{
    if (!p.L)
        PluginsApi::start(p);
}

void Plugins::stopPlugin(Plugin &p)
{
    const bool hadUi = p.settingsUi.isValid() || !p.panelsUi.isEmpty();
    PluginsApi::stop(p, !p.failing);
    p.settingsUi = QVariant();
    p.panelsUi.clear();
    p.uiState.clear();
    p.widgetIds.clear();
    p.callbacks.clear();
    if (hadUi)
        notifyUi(true);
}

void Plugins::updateEffects()
{
    QList<AudioEngine::Effect> effects;
    for (const auto &p : m_plugins)
        if (p->effect)
            effects.append(PluginsApi::effectFunction(p->effect));
    m_player->engine()->setEffects(effects);
}

void Plugins::effectFailed(const QString &id, const PluginsApi::Effect *effect, const QString &message)
{
    Plugin *p = find(id);
    if (p && p->L && p->effect.get() == effect)
        fail(*p, message);
}

void Plugins::fail(Plugin &p, const QString &message)
{
    if (p.failing)
        return;
    p.failing = true;
    qWarning().noquote() << "Plugin" << p.id << "crashed:" << message;
    // The first line for people; the traceback stays in the log.
    p.crash = message.section(QLatin1Char('\n'), 0, 0);
    // Stopped once the call that failed has returned: its Lua state is still
    // on the stack below us.
    Plugin *failed = &p;
    QMetaObject::invokeMethod(this, [this, failed] {
        const auto it = std::find_if(m_plugins.cbegin(), m_plugins.cend(),
                                     [failed](const auto &p) { return p.get() == failed; });
        if (it == m_plugins.cend())
            return; // removed meanwhile
        stopPlugin(*failed);
        m_enabled.removeAll(failed->id);
        saveEnabled();
        emit pluginsChanged();
        emit crashed(failed->name, failed->crash);
    }, Qt::QueuedConnection);
}

void Plugins::scan()
{
    unpackZips();
    static const QRegularExpression validId(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]*$"));
    std::vector<std::unique_ptr<Plugin>> found;
    QStringList ids;

    // Built-in plugins first, so a user's plugin can't take their ids.
    QFileInfoList dirs = QDir(kBuiltInDir).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    const qsizetype builtIns = dirs.size();
    dirs += QDir(folder()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (qsizetype i = 0; i < dirs.size(); ++i) {
        const QFileInfo &dir = dirs.at(i);
        const QString manifest = dir.filePath() + QLatin1Char('/') + kManifest;
        if (!QFile::exists(manifest))
            continue; // not a plugin (yet: maybe still being copied)

        auto p = std::make_unique<Plugin>();
        p->host = this;
        p->builtIn = i < builtIns;
        p->dir = p->builtIn ? dir.filePath() : dir.absoluteFilePath();
        p->id = dir.fileName();
        p->name = dir.fileName();
        p->fingerprint = fingerprint(p->dir);

        QString error;
        const QJsonObject json = readManifest(manifest, &error);
        if (json.isEmpty()) {
            p->problem = tr("plugin.json can't be read: %1").arg(error);
        } else {
            p->id = json.value(QStringLiteral("id")).toString(p->id);
            p->name = json.value(QStringLiteral("name")).toString(p->name);
            p->version = json.value(QStringLiteral("version")).toString();
            p->author = json.value(QStringLiteral("author")).toString();
            p->description = json.value(QStringLiteral("description")).toString();
            for (const QJsonValue &v : json.value(QStringLiteral("permissions")).toArray())
                p->permissions.append(v.toString());
            const int api = json.value(QStringLiteral("api")).toInt(0);

            const auto unknown = std::find_if(p->permissions.cbegin(), p->permissions.cend(),
                                              [](const QString &s) { return !kPermissions.contains(s); });
            if (!validId.match(p->id).hasMatch() || p->id == QLatin1String("enabled"))
                p->problem = tr("plugin.json has a bad id: use letters, digits, dots, dashes and underscores");
            else if (ids.contains(p->id))
                p->problem = tr("another plugin already uses the id “%1”").arg(p->id);
            else if (api < 1)
                p->problem = tr("plugin.json doesn't say which plugin API it uses (\"api\": 1)");
            else if (api > kApiVersion)
                p->problem = tr("needs a newer version of Musica");
            else if (unknown != p->permissions.cend())
                p->problem = tr("asks for an unknown permission: %1").arg(*unknown);
            else if (!QFile::exists(p->dir + QLatin1Char('/') + kMain))
                p->problem = tr("main.lua is missing");
        }
        const QString icon = p->dir + QStringLiteral("/icon.png");
        if (QFile::exists(icon))
            p->icon = PluginsApi::fileUrl(icon);
        ids.append(p->id);
        found.push_back(std::move(p));
    }

    // Keep the plugins that didn't change (running or not); stop the ones
    // that changed or are gone.
    for (auto &p : found) {
        for (auto &old : m_plugins) {
            if (old && old->dir == p->dir && old->id == p->id && old->fingerprint == p->fingerprint
                && old->problem == p->problem) {
                p = std::move(old);
                break;
            }
        }
    }
    // The new list goes in first: stopping a plugin with a UI makes QML read
    // m_plugins, where the ones kept above have left null pointers.
    m_plugins.swap(found);
    for (auto &old : found)
        if (old)
            stopPlugin(*old); // deleted when scan() returns; fail() checks for that

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(m_plugins.begin(), m_plugins.end(),
              [&collator](const auto &a, const auto &b) { return collator.compare(a->name, b->name) < 0; });

    if (m_started)
        for (const auto &p : m_plugins)
            if (!p->L && m_enabled.contains(p->id) && p->problem.isEmpty())
                startPlugin(*p);
    watch();
    emit pluginsChanged();
}

void Plugins::watch()
{
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());
    QStringList paths{folder()};
    for (const QFileInfo &dir : QDir(folder()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        // Folders see files appear and go; files see edits made in place.
        paths.append(dir.absoluteFilePath());
        QDirIterator it(dir.absoluteFilePath(), QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                        QDirIterator::Subdirectories);
        while (it.hasNext())
            paths.append(it.next());
    }
    m_watcher.addPaths(paths);
}

void Plugins::reload()
{
    scan();
}

void Plugins::openFolder()
{
    QDir().mkpath(folder());
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder()));
}

void Plugins::remove(const QString &id)
{
    Plugin *p = find(id);
    if (!p || p->builtIn)
        return;
    const QString name = p->name;
    stopPlugin(*p);
    m_enabled.removeAll(id);
    saveEnabled();
    if (!QFile::moveToTrash(p->dir))
        emit failed(tr("couldn't move “%1” to the trash").arg(name));
    else
        m_library->dropChanges(id); // its tags and covers go with it
    scan();
}

namespace {

// The plugin folders in `path`: itself, the folder of its plugin.json, or the
// plugin folders inside it.
QStringList pluginFolders(const QString &path)
{
    const QFileInfo info(path);
    if (info.isFile() && info.fileName() == kManifest)
        return {info.absolutePath()};
    if (info.isDir() && QFile::exists(info.absoluteFilePath() + QLatin1Char('/') + kManifest))
        return {info.absoluteFilePath()};
    QStringList found;
    if (info.isDir())
        for (const QFileInfo &sub : QDir(info.absoluteFilePath()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot))
            if (QFile::exists(sub.absoluteFilePath() + QLatin1Char('/') + kManifest))
                found.append(sub.absoluteFilePath());
    return found;
}

bool isZip(const QFileInfo &info)
{
    return info.isFile() && info.suffix().compare(QLatin1String("zip"), Qt::CaseInsensitive) == 0;
}

} // namespace

void Plugins::install(const QList<QUrl> &urls)
{
    // Zips are unpacked next to the plugins folder (same disk), then copied
    // in like folders.
    QTemporaryDir unpacked(Paths::dataDir() + QStringLiteral("/unpack-XXXXXX"));
    QStringList sources;
    bool zipFailed = false;
    for (const QUrl &url : urls) {
        const QFileInfo info(url.toLocalFile());
        if (!isZip(info)) {
            sources += pluginFolders(info.filePath());
            continue;
        }
        const QString dir = unpacked.filePath(QString::number(sources.size()) + QLatin1Char('-') + info.completeBaseName());
        if (const QString why = Catalog::unpackFile(QStringLiteral("plugins"), info.filePath(), dir); !why.isEmpty()) {
            emit failed(tr("couldn't unpack %1: %2").arg(info.fileName(), why));
            zipFailed = true;
            continue;
        }
        const QStringList found = pluginFolders(dir);
        if (found.isEmpty()) {
            emit failed(tr("%1 has no plugin in it: a plugin is a folder with a plugin.json file in it").arg(info.fileName()));
            zipFailed = true;
        }
        sources += found;
    }
    if (sources.isEmpty()) {
        if (!zipFailed)
            emit failed(tr("that isn't a plugin: a plugin is a folder with a plugin.json file in it"));
        return;
    }
    add(sources);
    scan();
}

void Plugins::add(const QStringList &sources)
{
    const QString plugins = QFileInfo(folder()).canonicalFilePath();
    for (const QString &source : sources) {
        const QString canonical = QFileInfo(source).canonicalFilePath();
        if (canonical.startsWith(plugins + QLatin1Char('/')))
            continue; // already in the plugins folder
        const QString folderName = QFileInfo(source).fileName();
        QString error;
        const QString name = readManifest(source + QLatin1Char('/') + kManifest, &error)
                                 .value(QStringLiteral("name")).toString(folderName);
        const QString target = folder() + QLatin1Char('/') + folderName;
        if (QFileInfo::exists(target)) {
            for (const auto &old : m_plugins)
                if (old->dir == QFileInfo(target).absoluteFilePath())
                    stopPlugin(*old);
            if (!QFile::moveToTrash(target)) {
                emit failed(tr("couldn't replace “%1”: its old folder can't be moved to the trash").arg(name));
                continue;
            }
        }
        if (copyFolder(source, target)) {
            emit installed(name);
        } else {
            QDir(target).removeRecursively(); // the half-copied folder we just made
            emit failed(tr("couldn't copy “%1” into the plugins folder").arg(name));
        }
    }
}

void Plugins::unpackZips()
{
    const QFileInfoList zips = QDir(folder()).entryInfoList({QStringLiteral("*.zip")}, QDir::Files);
    if (zips.isEmpty())
        return;
    QTemporaryDir unpacked(Paths::dataDir() + QStringLiteral("/unpack-XXXXXX"));
    for (const QFileInfo &zip : zips) {
        // Told once per zip as it is: one still being copied in is tried
        // again when it changes.
        const QString seen = QStringLiteral("%1|%2|%3").arg(zip.absoluteFilePath()).arg(zip.size())
                                 .arg(zip.lastModified().toMSecsSinceEpoch());
        if (m_badZips.contains(seen))
            continue;
        const QString dir = unpacked.filePath(zip.completeBaseName());
        QString why = Catalog::unpackFile(QStringLiteral("plugins"), zip.filePath(), dir);
        const QStringList found = why.isEmpty() ? pluginFolders(dir) : QStringList();
        if (why.isEmpty() && found.isEmpty())
            why = tr("there's no plugin in it: a plugin is a folder with a plugin.json file in it");
        if (!why.isEmpty()) {
            m_badZips.append(seen);
            emit failed(tr("couldn't unpack %1 in the plugins folder: %2").arg(zip.fileName(), why));
            continue;
        }
        add(found);
        if (!QFile::moveToTrash(zip.filePath()))
            QFile::remove(zip.filePath());
    }
}
