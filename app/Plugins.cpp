#include "app/Plugins.h"

#include "app/Paths.h"

#include <QCollator>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <algorithm>

namespace {

const QString kManifest = QStringLiteral("plugin.json");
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

Plugins::Plugins(QObject *parent) : QObject(parent)
{
    QDir().mkpath(folder()); // so it can be watched
    m_enabled = Settings().value(kEnabledKey).toStringList();
    m_rescan.setSingleShot(true);
    m_rescan.setInterval(500);
    connect(&m_rescan, &QTimer::timeout, this, &Plugins::scan);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_rescan, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_rescan, qOverload<>(&QTimer::start));
    scan();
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

void Plugins::startPlugin(Plugin &p)
{
    if (!p.L)
        PluginsApi::start(p);
}

void Plugins::stopPlugin(Plugin &p)
{
    PluginsApi::stop(p, !p.failing);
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
    static const QRegularExpression validId(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]*$"));
    std::vector<std::unique_ptr<Plugin>> found;
    QStringList ids;

    const QFileInfoList dirs = QDir(folder()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &dir : dirs) {
        const QString manifest = dir.filePath() + QLatin1Char('/') + kManifest;
        if (!QFile::exists(manifest))
            continue; // not a plugin (yet: maybe still being copied)

        auto p = std::make_unique<Plugin>();
        p->host = this;
        p->dir = dir.absoluteFilePath();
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
            p->icon = QUrl::fromLocalFile(icon).toString();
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
    for (auto &old : m_plugins)
        if (old)
            stopPlugin(*old); // its Plugin is deleted below; fail() checks for that
    m_plugins = std::move(found);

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
    if (!p)
        return;
    const QString name = p->name;
    stopPlugin(*p);
    m_enabled.removeAll(id);
    saveEnabled();
    if (!QFile::moveToTrash(p->dir))
        emit failed(tr("couldn't move “%1” to the trash").arg(name));
    scan();
}

void Plugins::install(const QList<QUrl> &urls)
{
    // Plugin folders among what was dropped.
    QStringList sources;
    for (const QUrl &url : urls) {
        const QFileInfo info(url.toLocalFile());
        if (info.isFile() && info.fileName() == kManifest) {
            sources.append(info.absolutePath());
        } else if (info.isDir() && QFile::exists(info.absoluteFilePath() + QLatin1Char('/') + kManifest)) {
            sources.append(info.absoluteFilePath());
        } else if (info.isDir()) {
            for (const QFileInfo &sub : QDir(info.absoluteFilePath()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot))
                if (QFile::exists(sub.absoluteFilePath() + QLatin1Char('/') + kManifest))
                    sources.append(sub.absoluteFilePath());
        }
    }
    if (sources.isEmpty()) {
        emit failed(tr("that isn't a plugin: a plugin is a folder with a plugin.json file in it"));
        return;
    }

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
    scan();
}
