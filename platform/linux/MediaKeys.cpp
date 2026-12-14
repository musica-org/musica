// Media keys on Linux: MPRIS (https://specifications.freedesktop.org/mpris-spec/latest/).
// Musica registers org.mpris.MediaPlayer2.musica on the session bus; media
// keys, the desktop's media widgets and playerctl then talk to it.
#include "platform/MediaKeys.h"

#include "audio/Player.h"
#include "library/Database.h"

#include <QCoreApplication>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QSqlQuery>
#include <QUrl>
#include <QWindow>

namespace {

const QString kObjectPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kPlayerInterface = QStringLiteral("org.mpris.MediaPlayer2.Player");

// The cover the library found for a song (embedded, or a file next to it).
QString coverFor(const QString &path)
{
    QSqlQuery q(Database::open(QStringLiteral("main")));
    q.prepare(QStringLiteral("SELECT cover_path FROM tracks WHERE path = ?"));
    q.addBindValue(path);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return {};
}

} // namespace

/// org.mpris.MediaPlayer2: who the player is, and raising or quitting it.
class MprisRoot : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ canQuit CONSTANT)
    Q_PROPERTY(bool CanRaise READ canRaise CONSTANT)
    Q_PROPERTY(bool HasTrackList READ hasTrackList CONSTANT)
    Q_PROPERTY(QString Identity READ identity CONSTANT)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry CONSTANT)
    Q_PROPERTY(QStringList SupportedUriSchemes READ none CONSTANT)
    Q_PROPERTY(QStringList SupportedMimeTypes READ none CONSTANT)

public:
    MprisRoot(QObject *parent, QWindow *window) : QDBusAbstractAdaptor(parent), m_window(window) {}

    bool canQuit() const { return true; }
    bool canRaise() const { return m_window != nullptr; }
    bool hasTrackList() const { return false; }
    QString identity() const { return QStringLiteral("Musica"); }
    QString desktopEntry() const { return QGuiApplication::desktopFileName(); }
    QStringList none() const { return {}; }

public slots:
    void Raise()
    {
        if (!m_window)
            return;
        m_window->show();
        m_window->raise();
        m_window->requestActivate();
    }
    void Quit() { QCoreApplication::quit(); }

private:
    QWindow *m_window;
};

/// org.mpris.MediaPlayer2.Player: the current song and its controls.
class MprisPlayer : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
    Q_PROPERTY(QString LoopStatus READ loopStatus WRITE setLoopStatus)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(bool Shuffle READ shuffle WRITE setShuffle)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(double MinimumRate READ rate)
    Q_PROPERTY(double MaximumRate READ rate)
    Q_PROPERTY(bool CanGoNext READ hasTrack)
    Q_PROPERTY(bool CanGoPrevious READ hasTrack)
    Q_PROPERTY(bool CanPlay READ hasTrack)
    Q_PROPERTY(bool CanPause READ hasTrack)
    Q_PROPERTY(bool CanSeek READ hasTrack)
    Q_PROPERTY(bool CanControl READ canControl)

public:
    MprisPlayer(QObject *parent, Player *player) : QDBusAbstractAdaptor(parent), m_player(player)
    {
        connect(player, &Player::playingChanged, this, [this] {
            changed({QStringLiteral("PlaybackStatus")});
            m_lastPosition = m_player->position();
            m_sinceLastPosition.restart();
        });
        connect(player, &Player::currentChanged, this, [this] {
            changed({QStringLiteral("Metadata"), QStringLiteral("CanGoNext"),
                     QStringLiteral("CanGoPrevious"), QStringLiteral("CanPlay"),
                     QStringLiteral("CanPause"), QStringLiteral("CanSeek"),
                     QStringLiteral("PlaybackStatus")});
            m_lastPosition = m_player->position();
            m_sinceLastPosition.restart();
        });
        connect(player, &Player::volumeChanged, this, [this] { changed({QStringLiteral("Volume")}); });
        connect(player, &Player::shuffleChanged, this, [this] { changed({QStringLiteral("Shuffle")}); });
        connect(player, &Player::repeatChanged, this, [this] { changed({QStringLiteral("LoopStatus")}); });
        // Position isn't announced as it moves (clients work it out from the
        // play state); only jumps are, with Seeked.
        connect(player, &Player::positionChanged, this, &MprisPlayer::checkForJump);
        m_sinceLastPosition.start();
    }

    QString playbackStatus() const
    {
        if (!m_player->hasTrack())
            return QStringLiteral("Stopped");
        return m_player->isPlaying() ? QStringLiteral("Playing") : QStringLiteral("Paused");
    }
    QString loopStatus() const
    {
        switch (m_player->repeat()) {
        case Player::RepeatAll: return QStringLiteral("Playlist");
        case Player::RepeatOne: return QStringLiteral("Track");
        default: return QStringLiteral("None");
        }
    }
    void setLoopStatus(const QString &status)
    {
        if (status == QLatin1String("Playlist"))
            m_player->setRepeat(Player::RepeatAll);
        else if (status == QLatin1String("Track"))
            m_player->setRepeat(Player::RepeatOne);
        else
            m_player->setRepeat(Player::RepeatOff);
    }
    double rate() const { return 1.0; }
    void setRate(double) {} // only normal speed
    bool shuffle() const { return m_player->shuffle(); }
    void setShuffle(bool on) { m_player->setShuffle(on); }
    double volume() const { return m_player->volume(); }
    void setVolume(double v) { m_player->setVolume(v); }
    qlonglong position() const { return m_player->position() * 1000; } // microseconds
    bool hasTrack() const { return m_player->hasTrack(); }
    bool canControl() const { return true; }

    QVariantMap metadata() const
    {
        if (!m_player->hasTrack())
            return {{QStringLiteral("mpris:trackid"),
                     QVariant::fromValue(QDBusObjectPath(QStringLiteral("/org/mpris/MediaPlayer2/TrackList/NoTrack")))}};
        QVariantMap m{
            {QStringLiteral("mpris:trackid"), QVariant::fromValue(trackId())},
            {QStringLiteral("mpris:length"), qlonglong(m_player->duration()) * 1000},
            {QStringLiteral("xesam:title"), m_player->title()},
            {QStringLiteral("xesam:album"), m_player->album()},
            {QStringLiteral("xesam:artist"), QStringList{m_player->artist()}},
            {QStringLiteral("xesam:url"), QUrl::fromLocalFile(m_player->currentPath()).toString()},
        };
        const QString cover = coverFor(m_player->currentPath());
        if (!cover.isEmpty())
            m.insert(QStringLiteral("mpris:artUrl"), QUrl::fromLocalFile(cover).toString());
        return m;
    }

public slots:
    void Next() { m_player->next(); }
    void Previous() { m_player->previous(); }
    void Pause()
    {
        if (m_player->isPlaying())
            m_player->toggle();
    }
    void PlayPause() { m_player->toggle(); }
    void Stop() { Pause(); } // Musica has no stop: pausing keeps the queue
    void Play()
    {
        if (!m_player->isPlaying())
            m_player->toggle();
    }
    void Seek(qlonglong offset) { m_player->seekBy(offset / 1000); }
    void SetPosition(const QDBusObjectPath &track, qlonglong position)
    {
        // Ignored if the song changed meanwhile, as the spec asks.
        if (!m_player->hasTrack() || track != trackId() || m_player->duration() <= 0)
            return;
        m_player->seekFraction(double(position / 1000) / double(m_player->duration()));
    }
    void OpenUri(const QString &) {}

signals:
    void Seeked(qlonglong Position);

private:
    // An id for the current song. The queue index is enough: SetPosition
    // only needs to tell whether the song changed.
    QDBusObjectPath trackId() const
    {
        return QDBusObjectPath(QStringLiteral("/org/musica/track/%1").arg(m_player->currentIndex()));
    }

    void changed(const QStringList &names)
    {
        QVariantMap values;
        for (const QString &name : names)
            values.insert(name, property(name.toLatin1().constData()));
        QDBusMessage msg = QDBusMessage::createSignal(
            kObjectPath, QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("PropertiesChanged"));
        msg << kPlayerInterface << values << QStringList();
        QDBusConnection::sessionBus().send(msg);
    }

    // Seeking (in Musica or through MPRIS) makes the position jump away from
    // where it would be by now: tell clients, so their progress bars follow.
    void checkForJump()
    {
        const qint64 now = m_player->position();
        const qint64 expected = m_lastPosition
            + (m_player->isPlaying() ? m_sinceLastPosition.elapsed() : 0);
        if (qAbs(now - expected) > 1000)
            emit Seeked(qlonglong(now) * 1000);
        m_lastPosition = now;
        m_sinceLastPosition.restart();
    }

    Player *m_player;
    qint64 m_lastPosition = 0;
    QElapsedTimer m_sinceLastPosition;
};

struct MediaKeys::Private
{
    bool registered = false;
};

MediaKeys::MediaKeys(Player *player, QWindow *window, QObject *parent)
    : QObject(parent), d(std::make_unique<Private>())
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return; // no session bus (e.g. a bare X session): no media keys
    new MprisRoot(this, window);     // adaptors belong to this object
    new MprisPlayer(this, player);
    if (!bus.registerObject(kObjectPath, this))
        return;
    // A second running copy gets a unique name, so both show up.
    d->registered = bus.registerService(QStringLiteral("org.mpris.MediaPlayer2.musica"))
        || bus.registerService(QStringLiteral("org.mpris.MediaPlayer2.musica.instance%1")
                                   .arg(QCoreApplication::applicationPid()));
}

MediaKeys::~MediaKeys()
{
    if (d->registered)
        QDBusConnection::sessionBus().unregisterObject(kObjectPath);
}

#include "MediaKeys.moc"
