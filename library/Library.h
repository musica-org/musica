#pragma once

#include <QAbstractItemModel>
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

#include <atomic>

class AlbumModel;

/// QML-facing library: watched folders, background scanning, album browsing.
/// The folders are watched while Musica runs: adding, removing or changing
/// songs in them rescans the library within 5 seconds, unless the window is
/// hidden in the tray (then once it comes back).
class Library : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *albums READ albums CONSTANT)
    /// Custom folders (Figma: options > files > "Custom folders").
    Q_PROPERTY(QStringList folders READ folders NOTIFY foldersChanged)
    /// Default folders (Figma: options > files > "Default folders").
    Q_PROPERTY(QString albumsFolder READ albumsFolder NOTIFY foldersChanged)
    /// `.m3u8` playlists; `<albums folder>/Playlists` unless one was chosen.
    Q_PROPERTY(QString playlistsFolder READ playlistsFolder NOTIFY foldersChanged)
    Q_PROPERTY(bool scanning READ isScanning NOTIFY scanningChanged)
    /// Songs still waiting to have their loudness measured (for ReplayGain
    /// on files without tags); 0 when done.
    Q_PROPERTY(int loudnessLeft READ loudnessLeft NOTIFY loudnessLeftChanged)
    /// Whether folder changes are picked up as they come (true while the
    /// window is shown, minimized included; false while hidden in the tray).
    /// Changes seen while false are scanned for when it turns true again.
    Q_PROPERTY(bool watching READ isWatching WRITE setWatching NOTIFY watchingChanged)

public:
    explicit Library(QObject *parent = nullptr);
    ~Library() override;

    QAbstractItemModel *albums() const;
    QStringList folders() const { return m_folders; }
    QString albumsFolder() const { return m_albumsFolder; }
    QString playlistsFolder() const;
    bool isScanning() const { return m_scanner.isRunning(); }
    int loudnessLeft() const { return m_loudnessLeft; }
    bool isWatching() const { return m_watching; }
    void setWatching(bool watching);

    Q_INVOKABLE void addFolder(const QUrl &folder);
    Q_INVOKABLE void removeFolder(const QString &path);
    Q_INVOKABLE void setAlbumsFolder(const QUrl &folder);
    Q_INVOKABLE void setPlaylistsFolder(const QUrl &folder);
    /// Scans the folders again, picking up new, changed and removed songs
    /// (the F5 hotkey; also runs by itself when a watched folder changes).
    Q_INVOKABLE void rescan();
    /// Returns [{ path, title, artist, album }] in disc/track order, ready for Player.playTracks().
    Q_INVOKABLE QVariantList tracksForAlbum(const QString &albumKey) const;
    /// Header info + tracks for the album page:
    /// { key, isSingle, title, artist, cover, totalMs,
    ///   tracks: [{ path, title, artist, album, durationMs, trackNo, cover }] }
    Q_INVOKABLE QVariantMap albumDetails(const QString &albumKey) const;
    /// All tags plus audio/file details of one file (see TagReader::describe).
    Q_INVOKABLE QVariantMap fileMetadata(const QString &path) const;

signals:
    void foldersChanged();
    void scanningChanged();
    void loudnessLeftChanged();
    void watchingChanged();

private:
    void loadFolders();
    QStringList scanRoots() const;
    /// Measures the songs that need it, in the background, after a scan.
    void startMeasuring();
    /// Watches exactly `dirs` (every folder the last scan went through).
    void watchFolders(const QStringList &dirs);
    /// A watched folder changed: rescan at the next check.
    void folderChanged();

    AlbumModel *m_albums;
    QStringList m_folders;
    QString m_albumsFolder;
    QString m_playlistsFolder; ///< chosen one; empty for the default
    /// The running scan; its result is every folder it went through.
    QFutureWatcher<QStringList> m_scanner;
    /// The library's folders and all their subfolders (QFileSystemWatcher
    /// doesn't look into subfolders by itself).
    QFileSystemWatcher m_folderWatcher;
    /// The next check for changes, 5 seconds after the first one seen.
    QTimer m_changeCheck;
    /// Folders changed since the last scan started.
    bool m_changesSeen = false;
    bool m_watching = true;
    bool m_rescanQueued = false;
    QFutureWatcher<void> m_meter;
    std::atomic<bool> m_stopMeasuring{false};
    int m_loudnessLeft = 0;
};
