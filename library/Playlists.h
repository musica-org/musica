#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class Library;

/// Playlists are .m3u8 files in the playlists folder (Library::playlistsFolder).
/// The files are the source of truth, so other players can read them and edits
/// made elsewhere show up here; nothing about playlists is stored in the database.
///
/// - Name = file name without extension; names are unique, ignoring case.
/// - Picture = the image named on an `#EXTIMG:` line in the file's header (a
///   de facto extended-M3U tag that other players skip), anywhere on disk:
///   relative to the playlist file when it's inside the playlists folder,
///   absolute otherwise. Musica never deletes that image; it's yours.
///   Without the line, an image beside the file with the same name
///   ("late nights.jpg", how earlier versions stored pictures). Without either,
///   or when the image is gone, the grid shows a mosaic of the first four
///   album covers.
/// - Paths are written relative to the playlist file. Songs that can't be found
///   are kept (shown as missing), since they may come back on the next scan.
class Playlists : public QObject
{
    Q_OBJECT
    /// [{ path, name, cover, mosaic: [url…], count, totalMs }], sorted by name.
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged)

public:
    explicit Playlists(Library *library, QObject *parent = nullptr);

    QVariantList list() const { return m_list; }

    /// { path, name, cover, mosaic, totalMs, missing,
    ///   tracks: [{ path, title, artist, album, durationMs, cover, missing }] }
    /// Empty map if the playlist doesn't exist.
    Q_INVOKABLE QVariantMap details(const QString &playlistPath) const;

    /// Returns "" if the name can be used for a new playlist (or for renaming
    /// `ignorePath`), otherwise a short reason to show the user.
    Q_INVOKABLE QString checkName(const QString &name, const QString &ignorePath = {}) const;

    // Each returns "" on success, otherwise an error message.
    Q_INVOKABLE QString create(const QString &name, const QVariantList &tracks = {},
                               const QUrl &picture = {});
    Q_INVOKABLE QString rename(const QString &playlistPath, const QString &newName);
    Q_INVOKABLE QString setPicture(const QString &playlistPath, const QUrl &picture);
    Q_INVOKABLE QString clearPicture(const QString &playlistPath);
    Q_INVOKABLE QString remove(const QString &playlistPath); ///< to the system trash

    /// How many of `tracks` are already in the playlist.
    Q_INVOKABLE int countDuplicates(const QString &playlistPath, const QVariantList &tracks) const;
    /// Appends tracks ([{ path, … }]); with skipDuplicates, leaves out songs
    /// already in the playlist. Returns the number added, or -1 on error.
    Q_INVOKABLE int addTracks(const QString &playlistPath, const QVariantList &tracks,
                              bool skipDuplicates = false);
    Q_INVOKABLE bool removeAt(const QString &playlistPath, int index);
    Q_INVOKABLE bool move(const QString &playlistPath, int from, int to);

    /// Path of the playlist with this name, or "".
    Q_INVOKABLE QString pathForName(const QString &name) const;

    // For plugins (musica.library.playlist): a plugin's playlists carry a
    // "#MUSICA-PLUGIN:<id>" line. Editing one by hand (adding, removing,
    // moving songs, renaming) drops the line: it's the user's from then on.
    /// Creates the playlist `name` with `paths`, or replaces the songs of the
    /// one `plugin` made (keeping its picture). Returns "" or an error.
    QString writeForPlugin(const QString &plugin, const QString &name, const QStringList &paths);
    /// Moves the playlist `name` that `plugin` made to the trash. Returns "" or an error.
    QString removeForPlugin(const QString &plugin, const QString &name);

signals:
    void listChanged();
    /// A playlist was renamed, so pages showing it can follow the new path.
    void renamed(const QString &oldPath, const QString &newPath);
    /// For the "added N songs to …" pill.
    void added(const QString &name, int count);
    /// A change (create, rename, picture, delete, add, remove, move) failed;
    /// `message` is for the user (shown in the pill).
    void failed(const QString &message);

private:
    struct Entry
    {
        QString location; ///< as written in the file (kept for missing songs)
        QString path;     ///< resolved absolute path ("" if not a local file)
        QString extTitle; ///< from \#EXTINF, used when the file can't be read
    };

    /// A playlist file: its songs and the picture from its header.
    struct File
    {
        QList<Entry> entries;
        QString image; ///< absolute path from \#EXTIMG ("" = none)
        QString plugin; ///< id from \#MUSICA-PLUGIN, for a plugin's playlist ("" = the user's)
    };

    void reload();
    /// Emits failed(message) and returns `message`.
    QString fail(const QString &message);
    void scheduleReload();
    void updateWatcher();
    File readFile(const QString &playlistPath) const;
    bool writeFile(const QString &playlistPath, const File &file) const;
    QVariantList resolveTracks(const QList<Entry> &entries) const;
    QString pictureFor(const QString &playlistPath) const;
    /// Same-name images beside the playlist (made by earlier versions).
    QStringList existingPictures(const QString &playlistPath) const;
    /// Writes the playlist back with `image` as its picture ("" = none), and
    /// trashes same-name pictures, which would otherwise come back as the
    /// fallback.
    QString writePicture(const QString &playlistPath, const QString &image);

    Library *m_library;
    QVariantList m_list;
    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;
};
