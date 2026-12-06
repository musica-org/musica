#include "library/Database.h"

#include "app/Paths.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>

namespace Database {

QString path()
{
    return Paths::dataDir() + QStringLiteral("/library.db");
}

QSqlDatabase open(const QString &connectionName)
{
    if (QSqlDatabase::contains(connectionName))
        return QSqlDatabase::database(connectionName);

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
    db.setDatabaseName(path());
    if (!db.open()) {
        qWarning() << "Cannot open library database:" << db.lastError().text();
        return db;
    }

    QSqlQuery q(db);
    q.exec(QStringLiteral("PRAGMA journal_mode=WAL"));
    q.exec(QStringLiteral("PRAGMA busy_timeout=5000"));
    q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS folders ("
                          " path TEXT PRIMARY KEY)"));
    q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS tracks ("
                          " id INTEGER PRIMARY KEY,"
                          " path TEXT NOT NULL UNIQUE,"
                          " mtime INTEGER NOT NULL,"
                          " title TEXT, artist TEXT, album TEXT, album_artist TEXT,"
                          " album_key TEXT NOT NULL,"
                          " track_no INTEGER, disc_no INTEGER,"
                          " duration_ms INTEGER,"
                          " cover_path TEXT)"));
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS tracks_album_key ON tracks(album_key)"));

    // Schema/data migrations, tracked with PRAGMA user_version.
    q.exec(QStringLiteral("PRAGMA user_version"));
    const int version = q.next() ? q.value(0).toInt() : 0;
    if (version < 2) {
        // v2: untagged songs are keyed as singles; force every file to be re-read.
        q.exec(QStringLiteral("UPDATE tracks SET mtime = -1"));
        q.exec(QStringLiteral("PRAGMA user_version = 2"));
    }
    if (version < 3) {
        // v3: track total and release type, to tell singles from albums; and
        // album tags lose a downloader's "Album - " prefix. Re-read every file.
        q.exec(QStringLiteral("ALTER TABLE tracks ADD COLUMN track_total INTEGER"));
        q.exec(QStringLiteral("ALTER TABLE tracks ADD COLUMN release_type TEXT"));
        q.exec(QStringLiteral("UPDATE tracks SET mtime = -1"));
        q.exec(QStringLiteral("PRAGMA user_version = 3"));
    }
    if (version < 4) {
        // v4: Paths::init() moved the cover thumbnails out of the old nested
        // cache folder, but tracks still point at it. Re-aim every cover that
        // is gone from its stored path but sits in today's covers folder.
        const QDir covers(Paths::cacheDir() + QStringLiteral("/covers"));
        QSqlQuery stale(db);
        stale.exec(QStringLiteral("SELECT DISTINCT cover_path FROM tracks"
                                  " WHERE cover_path IS NOT NULL AND cover_path <> ''"));
        QSqlQuery fix(db);
        fix.prepare(QStringLiteral("UPDATE tracks SET cover_path = ? WHERE cover_path = ?"));
        db.transaction();
        while (stale.next()) {
            const QString old = stale.value(0).toString();
            const QString moved = covers.filePath(QFileInfo(old).fileName());
            if (!QFileInfo::exists(old) && QFileInfo::exists(moved)) {
                fix.addBindValue(moved);
                fix.addBindValue(old);
                fix.exec();
            }
        }
        db.commit();
        q.exec(QStringLiteral("PRAGMA user_version = 4"));
    }
    return db;
}

} // namespace Database
