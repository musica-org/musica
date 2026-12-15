#include "app/Paths.h"
#include "platform/LegacySettings.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace {

/// The portable copy's `data` folder, or "" when this copy isn't portable.
QString portableData()
{
    static const QString dir = [] {
        const QDir root(QCoreApplication::applicationDirPath() + QStringLiteral("/.."));
        return QFileInfo::exists(root.filePath(QStringLiteral("portable.txt")))
                   ? QDir::cleanPath(root.absoluteFilePath(QStringLiteral("data")))
                   : QString();
    }();
    return dir;
}

/// `which` (or, portable, `sub` in the data folder), created if missing.
QString location(QStandardPaths::StandardLocation which, const QString &sub = QString())
{
    const QString dir = Paths::portable() ? portableData() + sub : QStandardPaths::writableLocation(which);
    QDir().mkpath(dir);
    return dir;
}

/// rename, or copy + remove when the two are on different volumes.
bool moveFile(const QString &from, const QString &to)
{
    if (QFile::rename(from, to))
        return true;
    if (QFile::copy(from, to)) {
        QFile::remove(from);
        return true;
    }
    qWarning() << "Could not move" << from << "to" << to;
    return false;
}

/// Where earlier versions kept things: organization and application were both
/// "Musica", so every folder was nested twice, the database sat in
/// AppDataLocation (Windows' Roaming profile) and settings used the native
/// format (registry, .conf, plist).
struct OldLocations
{
    QString data;
    QString cache;
};

OldLocations oldLocations()
{
    QCoreApplication::setOrganizationName(QStringLiteral("Musica"));
    OldLocations old{QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
                     QStandardPaths::writableLocation(QStandardPaths::CacheLocation)};
    QCoreApplication::setOrganizationName(QString());
    return old;
}

void migrateSettings()
{
    if (!LegacySettings::exist())
        return;
    if (!QFileInfo::exists(Paths::settingsFile())) {
        const QSettings old(QSettings::NativeFormat, QSettings::UserScope,
                            QStringLiteral("Musica"), QStringLiteral("Musica"));
        Settings settings;
        for (const QString &k : old.allKeys())
            settings.setValue(k, old.value(k));
        settings.sync();
        if (settings.status() != QSettings::NoError) {
            qWarning() << "Could not write" << Paths::settingsFile() << "- kept the old settings";
            return;
        }
    }
    LegacySettings::remove();
}

void migrateDatabase(const QString &oldDir)
{
    const QString newDir = Paths::dataDir();
    if (QDir(oldDir) == QDir(newDir) || !QFileInfo::exists(oldDir + QStringLiteral("/library.db"))
        || QFileInfo::exists(newDir + QStringLiteral("/library.db")))
        return;
    // SQLite's side files go with it, or recent writes would be lost.
    for (const char *suffix : {"", "-wal", "-shm", "-journal"}) {
        const QString name = QStringLiteral("/library.db") + QLatin1String(suffix);
        if (QFileInfo::exists(oldDir + name) && !moveFile(oldDir + name, newDir + name) && !*suffix)
            return;
    }
    QDir().rmdir(oldDir); // only if empty
    QDir().rmdir(QFileInfo(oldDir).path());
}

void migrateCache(const QString &oldDir)
{
    const QString newDir = Paths::cacheDir();
    if (QDir(oldDir) == QDir(newDir) || !QFileInfo(oldDir).isDir())
        return;
    // Keep the cover thumbnails if they can simply be moved; the rest is
    // Qt's own caches, which are rebuilt.
    const QString covers = QStringLiteral("/covers");
    if (QFileInfo(oldDir + covers).isDir() && !QFileInfo::exists(newDir + covers))
        QDir().rename(oldDir + covers, newDir + covers);
    QDir(oldDir).removeRecursively();
    // Windows nested the cache inside the old data folder (…\Musica\Musica\cache).
    QDir().rmdir(QFileInfo(oldDir).path());
}

} // namespace

namespace Paths {

void init()
{
    // A portable copy starts out on its own: what's in the usual places
    // belongs to an installed Musica.
    if (portable())
        return;
    // No organization: Qt would put it in front of the application name in
    // every path ("Musica/Musica").
    const OldLocations old = oldLocations();
    migrateSettings();
    migrateDatabase(old.data);
    migrateCache(old.cache);
}

QString dataDir()
{
    return location(QStandardPaths::AppLocalDataLocation);
}

QString cacheDir()
{
    return location(QStandardPaths::CacheLocation, QStringLiteral("/cache"));
}

bool portable()
{
    return !portableData().isEmpty();
}

QString settingsFile()
{
    return location(QStandardPaths::AppConfigLocation) + QStringLiteral("/settings.ini");
}

} // namespace Paths
