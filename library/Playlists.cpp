#include "library/Playlists.h"

#include "library/Database.h"
#include "library/Library.h"
#include "library/TagReader.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QSqlQuery>
#include <QUrlQuery>

namespace {

const QStringList kPlaylistSuffixes = {QStringLiteral("m3u8"), QStringLiteral("m3u")};
const QStringList kPictureSuffixes = {QStringLiteral("jpg"), QStringLiteral("jpeg"),
                                      QStringLiteral("png"), QStringLiteral("webp")};

// A file URL that changes when the file does, so QML's image cache doesn't
// keep showing an old picture after it's replaced.
QUrl versionedUrl(const QString &path)
{
    QUrl url = QUrl::fromLocalFile(path);
    url.setQuery(QStringLiteral("v=%1").arg(QFileInfo(path).lastModified().toMSecsSinceEpoch()));
    return url;
}

QString playlistName(const QString &playlistPath)
{
    return QFileInfo(playlistPath).completeBaseName();
}

struct TrackInfo
{
    QString title, artist, album, cover;
    qint64 durationMs = 0;
    bool missing = false;
};

// Song details: from the library database when the song is indexed, otherwise
// read from the file (songs outside the library still play), otherwise missing.
TrackInfo lookup(const QString &path, const QString &extTitle)
{
    TrackInfo info;
    if (!path.isEmpty()) {
        QSqlQuery q(Database::open(QStringLiteral("main")));
        q.prepare(QStringLiteral("SELECT title, artist, album, duration_ms, cover_path"
                                 " FROM library WHERE path = ?"));
        q.addBindValue(path);
        if (q.exec() && q.next()) {
            info.title = q.value(0).toString();
            info.artist = q.value(1).toString();
            info.album = q.value(2).toString();
            info.durationMs = q.value(3).toLongLong();
            info.cover = q.value(4).toString();
            if (QFileInfo::exists(path))
                return info;
        }
    }
    if (!path.isEmpty() && QFileInfo(path).isFile()) {
        TrackTags tags;
        if (TagReader::read(path, tags)) {
            info.title = tags.title;
            info.artist = tags.artist;
            info.album = tags.album;
            info.durationMs = tags.durationMs;
        }
    } else {
        info.missing = true;
    }
    if (info.title.isEmpty()) {
        // "#EXTINF:123,Artist - Title" text, or the file name.
        info.title = !extTitle.isEmpty() ? extTitle
                                         : QFileInfo(path).completeBaseName();
    }
    return info;
}

} // namespace

Playlists::Playlists(Library *library, QObject *parent) : QObject(parent), m_library(library)
{
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(250);
    connect(&m_reloadTimer, &QTimer::timeout, this, &Playlists::reload);

    // Edits made in other programs, or files dropped into the folder.
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &Playlists::scheduleReload);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &Playlists::scheduleReload);
    // A different albums folder means a different playlists folder; a finished
    // scan may have new titles or covers for the songs.
    connect(library, &Library::foldersChanged, this, &Playlists::scheduleReload);
    connect(library, &Library::scanningChanged, this, [this] {
        if (!m_library->isScanning())
            scheduleReload();
    });

    reload();
}

void Playlists::scheduleReload()
{
    m_reloadTimer.start();
}

void Playlists::updateWatcher()
{
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());

    const QString folder = m_library->playlistsFolder();
    if (folder.isEmpty() || !QFileInfo(folder).isDir())
        return;
    m_watcher.addPath(folder);
    for (const QVariant &p : std::as_const(m_list))
        m_watcher.addPath(p.toMap().value(QStringLiteral("path")).toString());
}

void Playlists::reload()
{
    m_list.clear();
    const QString folder = m_library->playlistsFolder();
    if (!folder.isEmpty()) {
        QDir dir(folder);
        const QFileInfoList files =
            dir.entryInfoList(QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase);
        QSet<QString> m3u8Names;
        for (const QFileInfo &fi : files)
            if (fi.suffix().compare(QLatin1String("m3u8"), Qt::CaseInsensitive) == 0)
                m3u8Names.insert(fi.completeBaseName().toLower());

        for (const QFileInfo &fi : files) {
            const QString suffix = fi.suffix().toLower();
            if (!kPlaylistSuffixes.contains(suffix))
                continue;
            // "x.m3u" next to "x.m3u8" would be two playlists with one name.
            if (suffix == QLatin1String("m3u") && m3u8Names.contains(fi.completeBaseName().toLower()))
                continue;
            const QVariantMap d = details(fi.absoluteFilePath());
            QVariantMap item;
            for (const char *key : {"path", "name", "cover", "mosaic", "totalMs", "plugin"})
                item.insert(QLatin1String(key), d.value(QLatin1String(key)));
            item.insert(QStringLiteral("count"), d.value(QStringLiteral("tracks")).toList().size());
            m_list.append(item);
        }
    }
    updateWatcher();
    emit listChanged();
}

namespace {

/// A location as written in a playlist (relative, absolute or file: URL) as an
/// absolute path; "" for stream URLs.
QString resolveLocation(const QDir &base, const QString &location)
{
    if (location.startsWith(QLatin1String("file:"), Qt::CaseInsensitive))
        return QUrl(location).toLocalFile();
    if (location.contains(QLatin1String("://")))
        return {};
    QString local = location;
    local.replace(QLatin1Char('\\'), QLatin1Char('/')); // Windows-written playlists
    return QDir::cleanPath(base.absoluteFilePath(local));
}

} // namespace

Playlists::File Playlists::readFile(const QString &playlistPath) const
{
    File file;
    QList<Entry> &entries = file.entries;
    QFile f(playlistPath);
    if (!f.open(QIODevice::ReadOnly))
        return file;
    QString text = QString::fromUtf8(f.readAll());
    if (text.startsWith(QChar(0xfeff)))
        text.remove(0, 1);

    const QDir base = QFileInfo(playlistPath).absoluteDir();
    QString extTitle;
    for (QString line : text.split(QLatin1Char('\n'))) {
        line = line.trimmed();
        if (line.isEmpty())
            continue;
        if (line.startsWith(QLatin1Char('#'))) {
            if (line.startsWith(QLatin1String("#EXTINF:"), Qt::CaseInsensitive)) {
                const int comma = line.indexOf(QLatin1Char(','));
                extTitle = comma >= 0 ? line.mid(comma + 1).trimmed() : QString();
            } else if (line.startsWith(QLatin1String("#EXTIMG:"), Qt::CaseInsensitive) && file.image.isEmpty()) {
                file.image = resolveLocation(base, line.mid(8).trimmed());
            } else if (line.startsWith(QLatin1String("#MUSICA-PLUGIN:")) && file.plugin.isEmpty()) {
                file.plugin = line.mid(15).trimmed();
            }
            continue;
        }
        Entry e;
        e.location = line;
        e.extTitle = extTitle;
        extTitle.clear();
        e.path = resolveLocation(base, line); // "" for a stream URL: listed, but not playable here
        entries.append(e);
    }
    return file;
}

bool Playlists::writeFile(const QString &playlistPath, const File &file) const
{
    const QDir base = QFileInfo(playlistPath).absoluteDir();
    QString out = QStringLiteral("#EXTM3U\n");
    if (!file.plugin.isEmpty())
        out += QStringLiteral("#MUSICA-PLUGIN:") + file.plugin + QLatin1Char('\n');
    if (!file.image.isEmpty()) {
        // Relative inside the playlists folder (so the folder can move as a
        // whole), absolute anywhere else.
        const QString rel = base.relativeFilePath(file.image);
        const bool inside = !rel.startsWith(QLatin1String("../")) && !QDir::isAbsolutePath(rel);
        out += QStringLiteral("#EXTIMG:") + (inside ? rel : QDir::cleanPath(file.image)) + QLatin1Char('\n');
    }
    for (const Entry &e : file.entries) {
        QString location = e.location;
        QString extinf;
        if (!e.path.isEmpty() && QFileInfo::exists(e.path)) {
            location = base.relativeFilePath(e.path);
            const TrackInfo t = lookup(e.path, e.extTitle);
            const QString label = t.artist.isEmpty() ? t.title : t.artist + QStringLiteral(" - ") + t.title;
            extinf = QStringLiteral("#EXTINF:%1,%2").arg(t.durationMs > 0 ? (t.durationMs + 500) / 1000 : -1).arg(label);
        } else if (!e.extTitle.isEmpty()) {
            extinf = QStringLiteral("#EXTINF:-1,%1").arg(e.extTitle);
        }
        if (!extinf.isEmpty())
            out += extinf + QLatin1Char('\n');
        out += location + QLatin1Char('\n');
    }

    QSaveFile f(playlistPath);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(out.toUtf8());
    return f.commit();
}

QVariantList Playlists::resolveTracks(const QList<Entry> &entries) const
{
    QVariantList tracks;
    for (const Entry &e : entries) {
        const TrackInfo t = lookup(e.path, e.extTitle);
        tracks.append(QVariantMap{
            {QStringLiteral("path"), e.path},
            {QStringLiteral("title"), t.title},
            {QStringLiteral("artist"), t.artist},
            {QStringLiteral("album"), t.album},
            {QStringLiteral("durationMs"), t.durationMs},
            {QStringLiteral("cover"), t.cover.isEmpty() ? QUrl() : QUrl::fromLocalFile(t.cover)},
            {QStringLiteral("missing"), t.missing},
        });
    }
    return tracks;
}

QStringList Playlists::existingPictures(const QString &playlistPath) const
{
    const QFileInfo pfi(playlistPath);
    const QString name = pfi.completeBaseName();
    QStringList pictures;
    const QFileInfoList files = pfi.absoluteDir().entryInfoList(QDir::Files);
    for (const QFileInfo &fi : files)
        if (fi.completeBaseName() == name && kPictureSuffixes.contains(fi.suffix().toLower()))
            pictures.append(fi.absoluteFilePath());
    return pictures;
}

QString Playlists::pictureFor(const QString &playlistPath) const
{
    const QString image = readFile(playlistPath).image;
    if (!image.isEmpty())
        return QFileInfo(image).isFile() ? image : QString(); // gone: mosaic
    QStringList pictures = existingPictures(playlistPath);
    // Prefer jpg, then jpeg, png, webp, if there's more than one.
    std::sort(pictures.begin(), pictures.end(), [](const QString &a, const QString &b) {
        return kPictureSuffixes.indexOf(QFileInfo(a).suffix().toLower())
               < kPictureSuffixes.indexOf(QFileInfo(b).suffix().toLower());
    });
    return pictures.value(0);
}

QVariantMap Playlists::details(const QString &playlistPath) const
{
    if (playlistPath.isEmpty() || !QFileInfo(playlistPath).isFile())
        return {};
    const File file = readFile(playlistPath);
    const QVariantList tracks = resolveTracks(file.entries);

    qint64 totalMs = 0;
    int missing = 0;
    QStringList mosaic; // first four distinct album covers
    for (const QVariant &v : tracks) {
        const QVariantMap t = v.toMap();
        if (t.value(QStringLiteral("missing")).toBool()) {
            ++missing;
            continue;
        }
        totalMs += t.value(QStringLiteral("durationMs")).toLongLong();
        const QString cover = t.value(QStringLiteral("cover")).toUrl().toString();
        if (!cover.isEmpty() && mosaic.size() < 4 && !mosaic.contains(cover))
            mosaic.append(cover);
    }

    const QString picture = pictureFor(playlistPath);
    return {
        {QStringLiteral("path"), playlistPath},
        {QStringLiteral("name"), playlistName(playlistPath)},
        {QStringLiteral("cover"), picture.isEmpty() ? QUrl() : versionedUrl(picture)},
        {QStringLiteral("mosaic"), mosaic},
        {QStringLiteral("totalMs"), totalMs},
        {QStringLiteral("missing"), missing},
        {QStringLiteral("tracks"), tracks},
        {QStringLiteral("plugin"), file.plugin},
    };
}

QString Playlists::pathForName(const QString &name) const
{
    const QString wanted = name.trimmed();
    for (const QVariant &v : m_list) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("name")).toString().compare(wanted, Qt::CaseInsensitive) == 0)
            return m.value(QStringLiteral("path")).toString();
    }
    return {};
}

QString Playlists::checkName(const QString &rawName, const QString &ignorePath) const
{
    const QString name = rawName.trimmed();
    if (name.isEmpty())
        return tr("give the playlist a name.");
    // Also rejected on Linux, so the folder can be synced to Windows.
    static const QString forbidden = QStringLiteral("/\\:*?\"<>|");
    for (const QChar c : name)
        if (forbidden.contains(c) || c.unicode() < 0x20)
            return QStringLiteral("names can't contain / \\ : * ? \" < > |");
    if (name.startsWith(QLatin1Char('.')))
        return tr("names can't start with a dot.");
    if (name.size() > 120)
        return tr("that name is too long.");
    if (m_library->playlistsFolder().isEmpty())
        return tr("set an albums folder in options › files first.");
    const QString existing = pathForName(name);
    if (!existing.isEmpty() && existing != ignorePath)
        return tr("you already have a playlist called “%1”.").arg(playlistName(existing));
    return {};
}

QString Playlists::fail(const QString &message)
{
    emit failed(message);
    return message;
}

QString Playlists::create(const QString &rawName, const QVariantList &tracks, const QUrl &picture)
{
    const QString error = checkName(rawName);
    if (!error.isEmpty())
        return fail(error);
    const QString folder = m_library->playlistsFolder();
    if (!QDir().mkpath(folder))
        return fail(tr("couldn't create the playlists folder."));
    const QString path = folder + QLatin1Char('/') + rawName.trimmed() + QStringLiteral(".m3u8");

    File file;
    for (const QVariant &v : tracks) {
        const QString p = v.toMap().value(QStringLiteral("path")).toString();
        if (!p.isEmpty())
            file.entries.append(Entry{p, p, {}});
    }
    const QList<Entry> &entries = file.entries;
    if (!writeFile(path, file))
        return fail(tr("couldn't write the playlist file."));
    if (!picture.isEmpty())
        setPicture(path, picture); // a failed picture still leaves a usable playlist

    reload();
    if (!entries.isEmpty())
        emit added(playlistName(path), int(entries.size()));
    return {};
}

QString Playlists::rename(const QString &playlistPath, const QString &rawName)
{
    const QString name = rawName.trimmed();
    const QFileInfo fi(playlistPath);
    if (name == fi.completeBaseName())
        return {};
    const QString error = checkName(name, playlistPath);
    if (!error.isEmpty())
        return fail(error);

    const QString dir = fi.absolutePath() + QLatin1Char('/');
    const QString newPath = dir + name + QLatin1Char('.') + fi.suffix();
    const QStringList pictures = existingPictures(playlistPath);

    // Through a temporary name, so a change of case also works on
    // case-insensitive file systems (Windows, macOS).
    auto move = [](const QString &from, const QString &to) {
        const QString tmp = to + QStringLiteral(".renaming");
        return QFile::rename(from, tmp) && QFile::rename(tmp, to);
    };
    if (!move(playlistPath, newPath))
        return fail(tr("couldn't rename the playlist file."));
    for (const QString &pic : pictures)
        move(pic, dir + name + QLatin1Char('.') + QFileInfo(pic).suffix());
    File file = readFile(newPath);
    if (!file.plugin.isEmpty()) {
        file.plugin.clear(); // renamed by hand: the user's now
        writeFile(newPath, file);
    }

    reload();
    emit renamed(playlistPath, newPath);
    return {};
}

QString Playlists::setPicture(const QString &playlistPath, const QUrl &picture)
{
    // The playlist points at the image where it is; nothing is copied.
    const QFileInfo src(picture.toLocalFile());
    if (!kPictureSuffixes.contains(src.suffix().toLower()))
        return fail(tr("pick a jpg, png or webp image."));
    if (!src.isFile())
        return fail(tr("couldn't find that picture."));
    return writePicture(playlistPath, src.absoluteFilePath());
}

QString Playlists::clearPicture(const QString &playlistPath)
{
    // Takes the picture off the playlist; the image file itself stays.
    return writePicture(playlistPath, {});
}

QString Playlists::writePicture(const QString &playlistPath, const QString &image)
{
    File file = readFile(playlistPath);
    if (!QFileInfo(playlistPath).isFile())
        return fail(tr("couldn't find the playlist file."));
    file.image = image;
    if (!writeFile(playlistPath, file))
        return fail(tr("couldn't write the playlist file."));
    // Same-name pictures were Musica's own copies; left there, they'd show up
    // again as the fallback. Not the one just chosen, if it's one of them.
    const QString chosen = QFileInfo(image).canonicalFilePath();
    for (const QString &pic : existingPictures(playlistPath))
        if (QFileInfo(pic).canonicalFilePath() != chosen)
            QFile::moveToTrash(pic) || QFile::remove(pic);
    reload();
    return {};
}

QString Playlists::remove(const QString &playlistPath)
{
    if (!QFile::moveToTrash(playlistPath))
        return fail(tr("couldn't move the playlist to the trash."));
    // Same-name pictures go with it; an #EXTIMG picture is the user's and stays.
    for (const QString &pic : existingPictures(playlistPath))
        QFile::moveToTrash(pic);
    reload();
    return {};
}

int Playlists::countDuplicates(const QString &playlistPath, const QVariantList &tracks) const
{
    QSet<QString> present;
    for (const Entry &e : readFile(playlistPath).entries)
        present.insert(e.path);
    int n = 0;
    for (const QVariant &v : tracks)
        if (present.contains(v.toMap().value(QStringLiteral("path")).toString()))
            ++n;
    return n;
}

int Playlists::addTracks(const QString &playlistPath, const QVariantList &tracks, bool skipDuplicates)
{
    File file = readFile(playlistPath);
    file.plugin.clear(); // edited by hand: the user's now
    QList<Entry> &entries = file.entries;
    QSet<QString> present;
    for (const Entry &e : std::as_const(entries))
        present.insert(e.path);

    int added = 0;
    for (const QVariant &v : tracks) {
        const QString p = v.toMap().value(QStringLiteral("path")).toString();
        if (p.isEmpty() || (skipDuplicates && present.contains(p)))
            continue;
        present.insert(p);
        entries.append(Entry{p, p, {}});
        ++added;
    }
    if (added > 0 && !writeFile(playlistPath, file)) {
        fail(tr("couldn't write the playlist file."));
        return -1;
    }
    reload();
    if (added > 0)
        emit this->added(playlistName(playlistPath), added);
    return added;
}

bool Playlists::removeAt(const QString &playlistPath, int index)
{
    File file = readFile(playlistPath);
    file.plugin.clear(); // edited by hand: the user's now
    QList<Entry> &entries = file.entries;
    if (index < 0 || index >= entries.size())
        return false;
    entries.removeAt(index);
    const bool ok = writeFile(playlistPath, file);
    if (!ok)
        fail(tr("couldn't write the playlist file."));
    reload();
    return ok;
}

bool Playlists::move(const QString &playlistPath, int from, int to)
{
    File file = readFile(playlistPath);
    file.plugin.clear(); // edited by hand: the user's now
    QList<Entry> &entries = file.entries;
    if (from < 0 || from >= entries.size() || to < 0 || to >= entries.size() || from == to)
        return false;
    entries.move(from, to);
    const bool ok = writeFile(playlistPath, file);
    if (!ok)
        fail(tr("couldn't write the playlist file."));
    reload();
    return ok;
}

QString Playlists::writeForPlugin(const QString &plugin, const QString &rawName, const QStringList &paths)
{
    const QString name = rawName.trimmed();
    QString path = pathForName(name);
    File file;
    if (!path.isEmpty()) {
        file = readFile(path);
        if (file.plugin != plugin)
            return tr("there's already a playlist called “%1” that this plugin didn't make").arg(name);
        file.entries.clear();
    } else {
        const QString error = checkName(name);
        if (!error.isEmpty())
            return error;
        const QString folder = m_library->playlistsFolder();
        if (!QDir().mkpath(folder))
            return tr("couldn't create the playlists folder.");
        path = folder + QLatin1Char('/') + name + QStringLiteral(".m3u8");
        file.plugin = plugin;
    }
    for (const QString &p : paths)
        file.entries.append(Entry{p, p, {}});
    if (!writeFile(path, file))
        return tr("couldn't write the playlist file.");
    reload();
    return {};
}

QString Playlists::removeForPlugin(const QString &plugin, const QString &name)
{
    const QString path = pathForName(name);
    if (path.isEmpty() || readFile(path).plugin != plugin)
        return tr("this plugin has no playlist called “%1”").arg(name.trimmed());
    if (!QFile::moveToTrash(path))
        return tr("couldn't move the playlist to the trash.");
    reload();
    return {};
}
