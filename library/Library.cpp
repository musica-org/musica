#include "library/Library.h"

#include "library/AlbumModel.h"
#include "library/Database.h"
#include "library/TagReader.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QImageReader>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include "app/Paths.h"
#include <QSqlQuery>
#include <QStandardPaths>
#include <QtConcurrent>
#include <QThread>

#include "audio/Decoder.h"
#include "audio/Loudness.h"

#include <functional>

namespace {

const QStringList kAudioPatterns = {
    QStringLiteral("*.mp3"), QStringLiteral("*.flac"), QStringLiteral("*.ogg"),
    QStringLiteral("*.oga"), QStringLiteral("*.opus"), QStringLiteral("*.m4a"),
    QStringLiteral("*.aac"), QStringLiteral("*.wav"),  QStringLiteral("*.aif"),
    QStringLiteral("*.aiff"), QStringLiteral("*.wma"), QStringLiteral("*.ape"),
    QStringLiteral("*.wv"),  QStringLiteral("*.mka"),  QStringLiteral("*.alac"),
    // Containers often used for downloaded audio (e.g. yt-dlp). Files without an
    // audio stream are rejected by TagReader.
    QStringLiteral("*.webm"), QStringLiteral("*.weba"), QStringLiteral("*.mp4"),
    QStringLiteral("*.m4b"), QStringLiteral("*.mpc"),  QStringLiteral("*.tta"),
    QStringLiteral("*.spx"), QStringLiteral("*.ac3"),  QStringLiteral("*.caf"),
    QStringLiteral("*.mkv"),
};

// Title fallback from the file name, without a trailing yt-dlp style
// video id: "Floods [R5pr9lDaEyw]" -> "Floods".
QString titleFromFileName(const QFileInfo &fi)
{
    static const QRegularExpression videoId(QStringLiteral("\\s*\\[[A-Za-z0-9_-]{11}\\]$"));
    QString name = fi.completeBaseName();
    name.remove(videoId);
    return name.isEmpty() ? fi.completeBaseName() : name;
}

const QStringList kCoverNames = {
    QStringLiteral("cover.jpg"), QStringLiteral("cover.png"), QStringLiteral("folder.jpg"),
    QStringLiteral("folder.png"), QStringLiteral("front.jpg"), QStringLiteral("front.png"),
    QStringLiteral("album.jpg"), QStringLiteral("album.png"),
};

QString coverCacheDir()
{
    const QString dir = Paths::cacheDir() + QStringLiteral("/covers");
    QDir().mkpath(dir);
    return dir;
}

QString folderCover(const QString &dirPath)
{
    const QDir dir(dirPath);
    const QStringList entries = dir.entryList(QDir::Files);
    for (const QString &wanted : kCoverNames)
        for (const QString &e : entries)
            if (e.compare(wanted, Qt::CaseInsensitive) == 0)
                return dir.filePath(e);
    return {};
}

// Runs on a worker thread with its own DB connection.
void scanInto(QSqlDatabase db, const QStringList &folders)
{
    const QString cacheDir = coverCacheDir();

    QHash<QString, qint64> known; // path -> mtime
    {
        QSqlQuery q(db);
        q.exec(QStringLiteral("SELECT path, mtime FROM tracks"));
        while (q.next())
            known.insert(q.value(0).toString(), q.value(1).toLongLong());
    }

    db.transaction();
    QSqlQuery upsert(db);
    upsert.prepare(QStringLiteral(
        "INSERT INTO tracks (path, mtime, title, artist, album, album_artist, album_key,"
        "                    track_no, disc_no, duration_ms, cover_path, track_total, release_type)"
        " VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)"
        " ON CONFLICT(path) DO UPDATE SET mtime=excluded.mtime, title=excluded.title,"
        "   artist=excluded.artist, album=excluded.album, album_artist=excluded.album_artist,"
        "   album_key=excluded.album_key, track_no=excluded.track_no, disc_no=excluded.disc_no,"
        "   duration_ms=excluded.duration_ms, cover_path=excluded.cover_path,"
        "   track_total=excluded.track_total, release_type=excluded.release_type,"
        "   loudness=NULL, peak=NULL")); // the file changed: measure it again

    QSet<QString> seen;
    QHash<QString, QString> dirCoverCache;
    for (const QString &folder : folders) {
        QDirIterator it(folder, kAudioPatterns, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QFileInfo fi(it.next());
            const QString path = fi.absoluteFilePath();
            seen.insert(path);
            const qint64 mtime = fi.lastModified().toSecsSinceEpoch();
            if (known.value(path, -1) == mtime)
                continue;

            TrackTags t;
            if (!TagReader::read(path, t))
                continue;

            const QString title = t.title.isEmpty() ? titleFromFileName(fi) : t.title;
            const QString artist = t.artist.isEmpty() ? QStringLiteral("Unknown artist") : t.artist;
            // A song without an album tag is a "single": its own entry keyed by path,
            // so untagged downloads don't all collapse into one "Unknown album".
            // Some downloaders tag albums as "Album - <name>".
            static const QRegularExpression albumPrefix(QStringLiteral("^album\\s+-\\s+(?=\\S)"),
                                                        QRegularExpression::CaseInsensitiveOption);
            const QString album = QString(t.album).remove(albumPrefix);
            const QString albumArtist = t.albumArtist.isEmpty() ? artist : t.albumArtist;
            const QString albumKey = Library::albumKey(path, album, albumArtist);

            QString coverPath;
            if (!t.coverData.isEmpty()) {
                const QByteArray hash = QCryptographicHash::hash(albumKey.toUtf8(),
                                                                 QCryptographicHash::Sha1).toHex();
                coverPath = cacheDir + QLatin1Char('/') + QString::fromLatin1(hash);
                if (!QFile::exists(coverPath)) {
                    QFile f(coverPath);
                    if (f.open(QIODevice::WriteOnly))
                        f.write(t.coverData);
                }
            } else {
                const QString dir = fi.absolutePath();
                auto c = dirCoverCache.constFind(dir);
                if (c == dirCoverCache.constEnd())
                    c = dirCoverCache.insert(dir, folderCover(dir));
                coverPath = *c;
            }

            upsert.addBindValue(path);
            upsert.addBindValue(mtime);
            upsert.addBindValue(title);
            upsert.addBindValue(artist);
            upsert.addBindValue(album);
            upsert.addBindValue(albumArtist);
            upsert.addBindValue(albumKey);
            upsert.addBindValue(t.trackNo);
            upsert.addBindValue(t.discNo);
            upsert.addBindValue(t.durationMs);
            upsert.addBindValue(coverPath);
            upsert.addBindValue(t.trackTotal);
            upsert.addBindValue(t.releaseType);
            upsert.exec();
        }
    }

    // Drop tracks whose files are gone or no longer under a watched folder.
    QSqlQuery del(db);
    del.prepare(QStringLiteral("DELETE FROM tracks WHERE path = ?"));
    for (auto it = known.cbegin(); it != known.cend(); ++it) {
        if (!seen.contains(it.key())) {
            del.addBindValue(it.key());
            del.exec();
        }
    }
    db.commit();
}

/// Measures every song not measured yet, for ReplayGain on files without
/// tags. Songs that do have tags get their tag value stored instead (no decode).
/// `left` is called with the number of songs still to go.
void measureLoudness(const std::atomic<bool> *cancel, const std::function<void(int)> &left)
{
    QThread::currentThread()->setPriority(QThread::LowestPriority); // playback comes first
    const QString name = QStringLiteral("loudness-meter");
    {
        QSqlDatabase db = Database::open(name);
        QStringList paths;
        QSqlQuery q(db);
        q.exec(QStringLiteral("SELECT path FROM tracks WHERE loudness IS NULL ORDER BY album_key, disc_no, track_no"));
        while (q.next())
            paths.append(q.value(0).toString());

        QSqlQuery update(db);
        update.prepare(QStringLiteral("UPDATE tracks SET loudness = ?, peak = ? WHERE path = ?"));
        for (qsizetype i = 0; i < paths.size() && !cancel->load(); ++i) {
            left(int(paths.size() - i));
            Loudness::Measurement m;
            Decoder tags;
            if (tags.open(paths[i], 48000, 2, AV_SAMPLE_FMT_FLT) && !std::isnan(tags.replayGain().trackGain)) {
                m.lufs = Loudness::kReferenceLufs - tags.replayGain().trackGain;
                m.peak = tags.replayGain().trackPeak;
            } else {
                tags.close();
                m = Loudness::measure(paths[i], cancel);
                if (cancel->load())
                    break;
            }
            update.addBindValue(std::isnan(m.lufs) ? Database::kUnmeasurable : m.lufs);
            update.addBindValue(std::isnan(m.peak) ? QVariant() : QVariant(m.peak));
            update.addBindValue(paths[i]);
            update.exec();
        }
    }
    QSqlDatabase::removeDatabase(name);
    left(0);
}

// Scans `folders` and returns them with all their subfolders, to watch;
// `skip` (the playlists folder) is left out of that list.
QStringList scanFolders(const QStringList &folders, const QString &skip)
{
    // Pool threads vary between runs, and a connection may only be used from
    // the thread that created it, so make a fresh one per scan.
    const QString name = QStringLiteral("scanner");
    scanInto(Database::open(name), folders);
    QSqlDatabase::removeDatabase(name);

    QStringList dirs;
    for (const QString &folder : folders) {
        dirs.append(folder);
        QDirIterator it(folder, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString dir = it.next();
            if (skip.isEmpty() || !(dir == skip || dir.startsWith(skip + QLatin1Char('/'))))
                dirs.append(dir);
        }
    }
    return dirs;
}

} // namespace

namespace {

QString settingsKeyAlbumsFolder() { return QStringLiteral("library/albumsFolder"); }
QString settingsKeyPlaylistsFolder() { return QStringLiteral("library/playlistsFolder"); }

bool isInside(const QString &path, const QString &folder)
{
    return path == folder || path.startsWith(folder + QLatin1Char('/'));
}

} // namespace

Library::Library(QObject *parent) : QObject(parent), m_albums(new AlbumModel(this))
{
    Database::open(QStringLiteral("main"));

    const QString defaultMusic =
        QDir::cleanPath(QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
    m_albumsFolder = Settings().value(settingsKeyAlbumsFolder(), defaultMusic).toString();
    m_playlistsFolder = Settings().value(settingsKeyPlaylistsFolder()).toString();

    loadFolders();
    m_albums->reload();

    // Changes come in bursts (a copy writes many files): look for them every
    // 5 seconds at most, so a long copy shows up album by album as it goes.
    m_changeCheck.setSingleShot(true);
    m_changeCheck.setInterval(5000);
    connect(&m_changeCheck, &QTimer::timeout, this, &Library::rescan);
    connect(&m_folderWatcher, &QFileSystemWatcher::directoryChanged, this,
            &Library::folderChanged);

    connect(&m_scanner, &QFutureWatcher<QStringList>::finished, this, [this] {
        watchFolders(m_scanner.result());
        updateChangedAlbums();
        m_albums->reload();
        emit scanningChanged();
        emit contentsChanged();
        if (m_rescanQueued) {
            m_rescanQueued = false;
            rescan();
        } else {
            startMeasuring();
        }
    });
    connect(&m_meter, &QFutureWatcher<void>::finished, this, [this] {
        if (m_rescanQueued) { // a rescan stopped the measuring: scan, then go on
            m_rescanQueued = false;
            rescan();
        }
    });

    rescan();
}

Library::~Library()
{
    m_stopMeasuring = true;
    m_meter.waitForFinished();
    m_scanner.waitForFinished();
}

QAbstractItemModel *Library::albums() const
{
    return m_albums;
}

QString Library::playlistsFolder() const
{
    if (!m_playlistsFolder.isEmpty())
        return m_playlistsFolder;
    return m_albumsFolder.isEmpty() ? QString() : m_albumsFolder + QStringLiteral("/Playlists");
}

void Library::loadFolders()
{
    QSqlDatabase db = Database::open(QStringLiteral("main"));
    // A custom folder that is the default albums folder would just be listed twice.
    QSqlQuery del(db);
    del.prepare(QStringLiteral("DELETE FROM folders WHERE path = ?"));
    del.addBindValue(m_albumsFolder);
    del.exec();

    m_folders.clear();
    QSqlQuery q(db);
    q.exec(QStringLiteral("SELECT path FROM folders ORDER BY path"));
    while (q.next())
        m_folders.append(q.value(0).toString());
    emit foldersChanged();
}

QStringList Library::scanRoots() const
{
    // Default albums folder + custom folders, without folders nested in another root.
    QStringList candidates = m_folders;
    if (!m_albumsFolder.isEmpty() && QFileInfo(m_albumsFolder).isDir())
        candidates.prepend(m_albumsFolder);

    QStringList roots;
    for (const QString &c : candidates) {
        bool nested = false;
        for (const QString &other : candidates)
            if (other != c && isInside(c, other))
                nested = true;
        if (!nested && !roots.contains(c))
            roots.append(c);
    }
    return roots;
}

void Library::addFolder(const QUrl &folder)
{
    const QString path = QDir::cleanPath(folder.toLocalFile());
    if (path.isEmpty() || !QFileInfo(path).isDir() || m_folders.contains(path)
        || path == m_albumsFolder)
        return;
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("INSERT OR IGNORE INTO folders (path) VALUES (?)"));
    q.addBindValue(path);
    q.exec();
    loadFolders();
    rescan();
}

void Library::removeFolder(const QString &path)
{
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("DELETE FROM folders WHERE path = ?"));
    q.addBindValue(path);
    q.exec();
    loadFolders();
    rescan(); // drops the folder's tracks
}

void Library::setAlbumsFolder(const QUrl &folder)
{
    const QString path = QDir::cleanPath(folder.toLocalFile());
    if (path.isEmpty() || !QFileInfo(path).isDir() || path == m_albumsFolder)
        return;
    m_albumsFolder = path;
    Settings().setValue(settingsKeyAlbumsFolder(), path);
    loadFolders();
    rescan();
}

void Library::setPlaylistsFolder(const QUrl &folder)
{
    const QString path = QDir::cleanPath(folder.toLocalFile());
    if (path.isEmpty() || !QFileInfo(path).isDir() || path == playlistsFolder())
        return;
    m_playlistsFolder = path;
    Settings().setValue(settingsKeyPlaylistsFolder(), path);
    emit foldersChanged(); // Playlists reloads from the new folder
    rescan();              // the scan leaves the playlists folder out
}

void Library::rescan()
{
    if (m_scanner.isRunning() || m_meter.isRunning()) {
        // After the scan; or once the measuring stops, which it does now
        // (the songs it hasn't reached may be gone after the scan).
        m_rescanQueued = true;
        m_stopMeasuring = true;
        return;
    }
    m_changesSeen = false; // this scan covers them
    m_changeCheck.stop();
    m_scanner.setFuture(QtConcurrent::run(scanFolders, scanRoots(), playlistsFolder()));
    emit scanningChanged();
}

void Library::folderChanged()
{
    m_changesSeen = true;
    // Not restarted by later changes: a copy that keeps going is still
    // picked up every 5 seconds.
    if (m_watching && !m_changeCheck.isActive())
        m_changeCheck.start();
}

void Library::setWatching(bool watching)
{
    if (watching == m_watching)
        return;
    m_watching = watching;
    if (!watching)
        m_changeCheck.stop(); // the changes stay seen, for later
    else if (m_changesSeen)
        rescan(); // catch up with what changed while hidden
    emit watchingChanged();
}

void Library::watchFolders(const QStringList &dirs)
{
    const QStringList watched = m_folderWatcher.directories();
    const QSet<QString> wanted(dirs.cbegin(), dirs.cend());
    const QSet<QString> current(watched.cbegin(), watched.cend());
    QStringList gone, added;
    for (const QString &d : watched)
        if (!wanted.contains(d))
            gone.append(d);
    for (const QString &d : dirs)
        if (!current.contains(d))
            added.append(d);
    if (!gone.isEmpty())
        m_folderWatcher.removePaths(gone);
    if (!added.isEmpty())
        m_folderWatcher.addPaths(added);
}

void Library::startMeasuring()
{
    if (m_meter.isRunning())
        return;
    m_stopMeasuring = false;
    m_meter.setFuture(QtConcurrent::run(measureLoudness, &m_stopMeasuring, [this](int left) {
        QMetaObject::invokeMethod(this, [this, left] {
            if (left == m_loudnessLeft)
                return;
            m_loudnessLeft = left;
            emit loudnessLeftChanged();
        }, Qt::QueuedConnection);
    }));
}

QVariantMap Library::albumDetails(const QString &albumKey) const
{
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("SELECT path, title, artist, album, album_artist, duration_ms,"
                             "       track_no, cover_path, track_total, release_type"
                             " FROM library WHERE album_key = ?"
                             " ORDER BY disc_no, track_no, path"));
    q.addBindValue(albumKey);
    q.exec();

    QVariantList tracks;
    QString album, albumArtist, cover, releaseType;
    int trackTotal = 0;
    qint64 totalMs = 0;
    while (q.next()) {
        const qint64 ms = q.value(5).toLongLong();
        totalMs += ms;
        if (tracks.isEmpty()) {
            album = q.value(3).toString();
            albumArtist = q.value(4).toString();
        }
        if (cover.isEmpty())
            cover = q.value(7).toString();
        trackTotal = qMax(trackTotal, q.value(8).toInt());
        if (releaseType.isEmpty())
            releaseType = q.value(9).toString();
        tracks.append(QVariantMap{{QStringLiteral("path"), q.value(0)},
                                  {QStringLiteral("title"), q.value(1)},
                                  {QStringLiteral("artist"), q.value(2)},
                                  {QStringLiteral("album"), q.value(3)},
                                  {QStringLiteral("durationMs"), ms},
                                  {QStringLiteral("trackNo"), q.value(6)}});
    }
    if (tracks.isEmpty())
        return {};

    // Every track carries the album cover, so the queue can show thumbnails.
    const QUrl coverUrl = cover.isEmpty() ? QUrl() : QUrl::fromLocalFile(cover);
    for (QVariant &t : tracks) {
        QVariantMap m = t.toMap();
        m.insert(QStringLiteral("cover"), coverUrl);
        t = m;
    }

    const QString firstTitle = tracks.first().toMap().value(QStringLiteral("title")).toString();
    const bool single = AlbumModel::isSingle(album, int(tracks.size()), firstTitle, trackTotal, releaseType);
    return {
        {QStringLiteral("key"), albumKey},
        {QStringLiteral("isSingle"), single},
        {QStringLiteral("title"), album.isEmpty() ? firstTitle : album},
        {QStringLiteral("artist"), albumArtist},
        {QStringLiteral("cover"), coverUrl},
        {QStringLiteral("totalMs"), totalMs},
        {QStringLiteral("tracks"), tracks},
    };
}

QVariantMap Library::fileMetadata(const QString &path) const
{
    return TagReader::describe(path);
}

QVariantList Library::tracksForAlbum(const QString &albumKey) const
{
    QVariantList out;
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("SELECT path, title, artist, album FROM library WHERE album_key = ?"
                             " ORDER BY disc_no, track_no, path"));
    q.addBindValue(albumKey);
    q.exec();
    while (q.next())
        out.append(QVariantMap{{QStringLiteral("path"), q.value(0)},
                               {QStringLiteral("title"), q.value(1)},
                               {QStringLiteral("artist"), q.value(2)},
                               {QStringLiteral("album"), q.value(3)}});
    return out;
}

// --- Plugins' changes ---------------------------------------------------------------

QString Library::albumKey(const QString &path, const QString &album, const QString &albumArtist)
{
    return album.isEmpty() ? QStringLiteral("single") + QChar(0x1f) + path
                           : albumArtist.toLower() + QChar(0x1f) + album.toLower();
}

QVariantList Library::albumList()
{
    if (m_changePending)
        m_albums->reload(); // a change made just before, still to be shown
    QVariantList out;
    for (const AlbumEntry &a : m_albums->entries())
        out.append(QVariantMap{{QStringLiteral("key"), a.key},
                               {QStringLiteral("title"), a.title},
                               {QStringLiteral("artist"), a.artist},
                               {QStringLiteral("cover"), a.coverPath.isEmpty() ? QString()
                                                         : QUrl::fromLocalFile(a.coverPath).toString()},
                               {QStringLiteral("tracks"), a.trackCount},
                               {QStringLiteral("single"), a.isSingle}});
    return out;
}

QVariantMap Library::track(const QString &path) const
{
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("SELECT path, title, artist, album, album_artist, album_key, duration_ms,"
                             "       track_no, disc_no, cover_path FROM library WHERE path = ?"));
    q.addBindValue(path);
    if (!q.exec() || !q.next())
        return {};
    const QString cover = q.value(9).toString();
    return {{QStringLiteral("path"), q.value(0)},
            {QStringLiteral("title"), q.value(1)},
            {QStringLiteral("artist"), q.value(2)},
            {QStringLiteral("album"), q.value(3)},
            {QStringLiteral("albumArtist"), q.value(4)},
            {QStringLiteral("albumKey"), q.value(5)},
            {QStringLiteral("duration"), q.value(6).toLongLong()},
            {QStringLiteral("trackNo"), q.value(7).toInt()},
            {QStringLiteral("discNo"), q.value(8).toInt()},
            {QStringLiteral("cover"), cover.isEmpty() ? QString() : QUrl::fromLocalFile(cover).toString()}};
}

QString Library::setTags(const QString &plugin, const QString &path, const QVariantMap &tags)
{
    QSqlDatabase db = Database::open(QStringLiteral("main"));
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT album, album_artist FROM tracks WHERE path = ?"));
    q.addBindValue(path);
    if (!q.exec() || !q.next())
        return tr("this song isn't in the library");
    const QString fileAlbum = q.value(0).toString();
    const QString fileAlbumArtist = q.value(1).toString();

    if (tags.isEmpty()) {
        q.prepare(QStringLiteral("DELETE FROM overrides WHERE path = ?"));
        q.addBindValue(path);
    } else {
        // NULL keeps the file's tag; "" (not NULL) is a real value, e.g. no album.
        const auto value = [&tags](const char *key) {
            const QString k = QString::fromLatin1(key);
            if (!tags.contains(k))
                return QVariant(QMetaType::fromType<QString>());
            const QString text = tags.value(k).toString();
            return QVariant(text.isEmpty() ? QStringLiteral("") : text);
        };
        const bool movesAlbum = tags.contains(QStringLiteral("album")) || tags.contains(QStringLiteral("albumArtist"));
        const QString key = albumKey(path, tags.value(QStringLiteral("album"), fileAlbum).toString(),
                                     tags.value(QStringLiteral("albumArtist"), fileAlbumArtist).toString());
        q.prepare(QStringLiteral("INSERT OR REPLACE INTO overrides"
                                 " (path, plugin, title, artist, album, album_artist, album_key)"
                                 " VALUES (?,?,?,?,?,?,?)"));
        q.addBindValue(path);
        q.addBindValue(plugin);
        q.addBindValue(value("title"));
        q.addBindValue(value("artist"));
        q.addBindValue(value("album"));
        q.addBindValue(value("albumArtist"));
        q.addBindValue(movesAlbum ? QVariant(key) : QVariant(QMetaType::fromType<QString>()));
    }
    if (!q.exec())
        return tr("couldn't save the change in the library");
    changed();
    return {};
}

QString Library::setCover(const QString &plugin, const QString &albumKey, const QByteArray &image)
{
    QSqlDatabase db = Database::open(QStringLiteral("main"));
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT 1 FROM library WHERE album_key = ? LIMIT 1"));
    q.addBindValue(albumKey);
    if (!q.exec() || !q.next())
        return tr("there's no album with this key");

    QString old;
    q.prepare(QStringLiteral("SELECT cover_path FROM album_overrides WHERE album_key = ?"));
    q.addBindValue(albumKey);
    if (q.exec() && q.next())
        old = q.value(0).toString();

    if (image.isEmpty()) {
        q.prepare(QStringLiteral("DELETE FROM album_overrides WHERE album_key = ?"));
        q.addBindValue(albumKey);
    } else {
        QBuffer buffer;
        buffer.setData(image);
        QImageReader reader(&buffer);
        if (!reader.canRead() || reader.size().isEmpty())
            return tr("this isn't an image Musica can show");
        // Named after the picture, so a new cover is a new URL (QML caches images).
        const QString path = coverCacheDir() + QStringLiteral("/plugin-")
                           + QString::fromLatin1(QCryptographicHash::hash(image, QCryptographicHash::Sha1).toHex());
        QFile f(path);
        if (!f.exists() && (!f.open(QIODevice::WriteOnly) || f.write(image) != image.size())) {
            f.remove();
            return tr("couldn't save the cover");
        }
        q.prepare(QStringLiteral("INSERT OR REPLACE INTO album_overrides (album_key, plugin, cover_path)"
                                 " VALUES (?,?,?)"));
        q.addBindValue(albumKey);
        q.addBindValue(plugin);
        q.addBindValue(path);
    }
    if (!q.exec())
        return tr("couldn't save the change in the library");
    if (!old.isEmpty())
        removeUnusedCover(old);
    changed();
    return {};
}

void Library::dropChanges(const QString &plugin)
{
    QSqlDatabase db = Database::open(QStringLiteral("main"));
    QSqlQuery q(db);
    QStringList covers;
    q.prepare(QStringLiteral("SELECT cover_path FROM album_overrides WHERE plugin = ?"));
    q.addBindValue(plugin);
    q.exec();
    while (q.next())
        covers.append(q.value(0).toString());
    q.prepare(QStringLiteral("DELETE FROM album_overrides WHERE plugin = ?"));
    q.addBindValue(plugin);
    const bool albums = q.exec() && q.numRowsAffected() > 0;
    q.prepare(QStringLiteral("DELETE FROM overrides WHERE plugin = ?"));
    q.addBindValue(plugin);
    const bool songs = q.exec() && q.numRowsAffected() > 0;
    for (const QString &cover : std::as_const(covers))
        removeUnusedCover(cover);
    if (albums || songs)
        changed();
}

void Library::removeUnusedCover(const QString &path)
{
    if (!QFileInfo(path).fileName().startsWith(QLatin1String("plugin-")))
        return;
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("SELECT 1 FROM album_overrides WHERE cover_path = ? LIMIT 1"));
    q.addBindValue(path);
    if (q.exec() && !q.next())
        QFile::remove(path);
}

void Library::updateChangedAlbums()
{
    QSqlDatabase db = Database::open(QStringLiteral("main"));
    QSqlQuery q(db);
    q.exec(QStringLiteral("SELECT o.path, COALESCE(o.album, t.album), COALESCE(o.album_artist, t.album_artist),"
                          "       o.album_key"
                          " FROM overrides o JOIN tracks t ON t.path = o.path"
                          " WHERE o.album IS NOT NULL OR o.album_artist IS NOT NULL"));
    QSqlQuery update(db);
    update.prepare(QStringLiteral("UPDATE overrides SET album_key = ? WHERE path = ?"));
    db.transaction();
    while (q.next()) {
        const QString path = q.value(0).toString();
        const QString key = albumKey(path, q.value(1).toString(), q.value(2).toString());
        if (key != q.value(3).toString()) {
            update.addBindValue(key);
            update.addBindValue(path);
            update.exec();
        }
    }
    db.commit();
}

void Library::changed()
{
    if (m_changePending)
        return;
    m_changePending = true;
    QTimer::singleShot(0, this, [this] {
        m_changePending = false;
        m_albums->reload();
        emit contentsChanged();
    });
}
