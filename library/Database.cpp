#include "library/Database.h"

#include "app/Paths.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

#include <algorithm>
#include <atomic>
#include <QDebug>

namespace {

// Re-aims every cover in `table` that is gone from its stored path but sits
// in today's covers folder (the cache moved).
void reaimCovers(QSqlDatabase &db, const QString &table)
{
    const QDir covers(Paths::cacheDir() + QStringLiteral("/covers"));
    QSqlQuery stale(db);
    stale.exec(QStringLiteral("SELECT DISTINCT cover_path FROM %1"
                              " WHERE cover_path IS NOT NULL AND cover_path <> ''").arg(table));
    QSqlQuery fix(db);
    fix.prepare(QStringLiteral("UPDATE %1 SET cover_path = ? WHERE cover_path = ?").arg(table));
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
}

} // namespace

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

    // Changes plugins made (musica.library), kept apart from the tags read
    // from the files so a rescan never undoes them, and the files are never
    // written. `plugin` is the plugin that made the change. album_key is
    // set when the album or album artist is changed: computed by Musica like
    // the scanner's (Unicode lower case), so the song joins its new album.
    q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS overrides ("
                          " path TEXT PRIMARY KEY, plugin TEXT NOT NULL,"
                          " title TEXT, artist TEXT, album TEXT, album_artist TEXT, album_key TEXT)"));
    q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS album_overrides ("
                          " album_key TEXT PRIMARY KEY, plugin TEXT NOT NULL, cover_path TEXT)"));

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
        // cache folder, but tracks still point at it.
        reaimCovers(db, QStringLiteral("tracks"));
        q.exec(QStringLiteral("PRAGMA user_version = 4"));
    }
    // A portable copy's folder can move (another drive letter), and the cover
    // thumbnails with it. Once per start, on the first connection.
    static std::atomic_bool portableChecked = false;
    if (Paths::portable() && !portableChecked.exchange(true)) {
        reaimCovers(db, QStringLiteral("tracks"));
        reaimCovers(db, QStringLiteral("album_overrides"));
    }
    if (version < 5) {
        // v5: measured loudness (LUFS) and sample peak, for ReplayGain on
        // songs without tags. Filled in the background by Library.
        q.exec(QStringLiteral("ALTER TABLE tracks ADD COLUMN loudness REAL"));
        q.exec(QStringLiteral("ALTER TABLE tracks ADD COLUMN peak REAL"));
        q.exec(QStringLiteral("PRAGMA user_version = 5"));
    }
    if (version < 6) {
        // v6: plugins' changes (the overrides tables above, the library view
        // below).
        q.exec(QStringLiteral("PRAGMA user_version = 6"));
    }
    // What the app shows: the tracks with the plugins' changes on top. After
    // the migrations, which add some of its columns to tracks. Read
    // from this; write to tracks. (A change to it needs DROP VIEW in a
    // migration: IF NOT EXISTS keeps an old definition.)
    q.exec(QStringLiteral(
        "CREATE VIEW IF NOT EXISTS library AS"
        " SELECT s.id, s.path, s.mtime, s.title, s.artist, s.album, s.album_artist, s.album_key,"
        "        s.track_no, s.disc_no, s.duration_ms, COALESCE(a.cover_path, s.cover_path) AS cover_path,"
        "        s.track_total, s.release_type, s.loudness, s.peak"
        " FROM (SELECT t.id, t.path, t.mtime,"
        "              COALESCE(o.title, t.title) AS title, COALESCE(o.artist, t.artist) AS artist,"
        "              COALESCE(o.album, t.album) AS album,"
        "              COALESCE(o.album_artist, t.album_artist) AS album_artist,"
        "              COALESCE(o.album_key, t.album_key) AS album_key,"
        "              t.track_no, t.disc_no, t.duration_ms, t.cover_path, t.track_total,"
        "              t.release_type, t.loudness, t.peak"
        "       FROM tracks t LEFT JOIN overrides o ON o.path = t.path) s"
        " LEFT JOIN album_overrides a ON a.album_key = s.album_key"));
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
        q.prepare(QStringLiteral("SELECT loudness, peak, duration_ms FROM library WHERE album_key ="
                                 " (SELECT album_key FROM library WHERE path = ?)"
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
