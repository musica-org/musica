#include "library/Database.h"

#include "app/Paths.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

#include <algorithm>
#include <atomic>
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
    if (version < 5) {
        // v5: measured loudness (LUFS) and sample peak, for ReplayGain on
        // songs without tags. Filled in the background by Library.
        q.exec(QStringLiteral("ALTER TABLE tracks ADD COLUMN loudness REAL"));
        q.exec(QStringLiteral("ALTER TABLE tracks ADD COLUMN peak REAL"));
        q.exec(QStringLiteral("PRAGMA user_version = 5"));
    }
    return db;
}

StoredLoudness loudness(const QString &path)
{
    // The audio engine asks from its decoder thread, which comes and goes:
    // a short-lived connection with a name of its own each time.
    static std::atomic<int> counter{0};
    const QString name = QStringLiteral("loudness-%1").arg(counter++);
    StoredLoudness result;
    {
        QSqlDatabase db = open(name);
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT loudness, peak, duration_ms FROM tracks WHERE album_key ="
                                 " (SELECT album_key FROM tracks WHERE path = ?)"
                                 " ORDER BY path = ? DESC")); // the song itself first
        q.addBindValue(path);
        q.addBindValue(path);
        q.exec();
        // The album's loudness: its songs' energies, weighted by length (close
        // to measuring them back to back).
        double energy = 0, totalMs = 0, peak = 0;
        bool first = true, albumComplete = true;
        while (q.next()) {
            const bool measured = !q.value(0).isNull();
            const double lufs = q.value(0).toDouble();
            const double songPeak = q.value(1).isNull() ? NAN : q.value(1).toDouble();
            if (first && measured && lufs > -70.0) {
                result.trackLufs = lufs;
                result.trackPeak = songPeak;
            }
            first = false;
            if (!measured) {
                albumComplete = false;
                continue;
            }
            if (lufs <= -70.0)
                continue; // silent or unmeasurable: leave it out
            const double ms = std::max(1.0, q.value(2).toDouble());
            energy += ms * std::pow(10.0, lufs / 10.0);
            totalMs += ms;
            if (!std::isnan(songPeak))
                peak = std::max(peak, songPeak);
        }
        if (albumComplete && totalMs > 0) {
            result.albumLufs = 10.0 * std::log10(energy / totalMs);
            result.albumPeak = peak > 0 ? peak : NAN;
        }
    }
    QSqlDatabase::removeDatabase(name);
    return result;
}

} // namespace Database
