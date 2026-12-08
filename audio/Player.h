#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <array>
#include <functional>

struct ReplayGainTags;

class AudioEngine;

/// QML-facing playback controller: owns the play queue and drives AudioEngine.
class Player : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(bool hasTrack READ hasTrack NOTIFY currentChanged)
    Q_PROPERTY(QString title READ title NOTIFY currentChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY currentChanged)
    Q_PROPERTY(QString album READ album NOTIFY currentChanged)
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY currentChanged)
    /// Play queue: list of track maps, and the index of the current one (-1 = none).
    Q_PROPERTY(QVariantList queue READ queue NOTIFY queueChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentChanged)

    // Audio settings (options › audio), saved between runs.
    /// Player-bar volume slider, 0..1, as a fraction of globalVolume.
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)
    /// "global app volume" (options › audio), 0.1..1 (1 = the file's full level).
    /// The sound level is globalVolume × volume, on a perceptual scale, so
    /// changing it scales everything and leaves the player-bar slider in place.
    Q_PROPERTY(qreal globalVolume READ globalVolume WRITE setGlobalVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool crossfade READ crossfade WRITE setCrossfade NOTIFY crossfadeChanged)
    Q_PROPERTY(qreal crossfadeSeconds READ crossfadeSeconds WRITE setCrossfadeSeconds NOTIFY crossfadeChanged)
    /// [{ id, name }]; the first entry (id "") follows the system default.
    Q_PROPERTY(QVariantList outputDevices READ outputDevices NOTIFY outputDevicesChanged)
    Q_PROPERTY(QString outputDevice READ outputDevice WRITE setOutputDevice NOTIFY outputDevicesChanged)
    /// 0 off, 1 track, 2 album, 3 global (AudioEngine::ReplayGainMode):
    /// global uses the album gain while an album plays in order, the track
    /// gain when the queue mixes songs (shuffle, playlists, singles).
    Q_PROPERTY(int replayGain READ replayGain WRITE setReplayGain NOTIFY replayGainChanged)
    /// The gain the playing song gets, in dB; NaN when it has no tags or
    /// ReplayGain is off.
    Q_PROPERTY(qreal currentReplayGain READ currentReplayGain NOTIFY replayGainChanged)
    Q_PROPERTY(bool equalizer READ equalizer WRITE setEqualizer NOTIFY equalizerChanged)
    /// 10 values in dB, -12..12, for 31 Hz … 16 kHz.
    Q_PROPERTY(QVariantList equalizerGains READ equalizerGains NOTIFY equalizerChanged)
    /// One of equalizerPresets, or "custom" once a band is moved by hand.
    Q_PROPERTY(QString equalizerPreset READ equalizerPreset WRITE setEqualizerPreset NOTIFY equalizerChanged)
    Q_PROPERTY(QStringList equalizerPresets READ equalizerPresets CONSTANT)

    // Play order, saved between runs.
    /// Shuffle: the current song moves to the top of the queue and the rest
    /// follow in random order. Turning it off puts the queue back in its
    /// original order (songs added meanwhile keep their place), and playback
    /// carries on from the current song.
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY shuffleChanged)
    Q_PROPERTY(RepeatMode repeat READ repeat WRITE setRepeat NOTIFY repeatChanged)

public:
    enum RepeatMode {
        RepeatOff, ///< stop after the last song
        RepeatAll, ///< after the last song, start the queue again
        RepeatOne, ///< play the current song again; next / previous still move on
    };
    Q_ENUM(RepeatMode)

    explicit Player(QObject *parent = nullptr);

    bool isPlaying() const;
    bool hasTrack() const { return m_index >= 0; }
    /// The audio output (for Plugins: audio effects).
    AudioEngine *engine() const { return m_engine; }
    QString title() const;
    QString artist() const;
    QString album() const;
    QString currentPath() const;
    qint64 position() const;
    qint64 duration() const;
    QVariantList queue() const { return m_queue; }
    int currentIndex() const { return m_index; }

    qreal volume() const { return m_volume; }
    void setVolume(qreal v);
    qreal globalVolume() const { return m_globalVolume; }
    void setGlobalVolume(qreal v);
    bool crossfade() const { return m_crossfade; }
    void setCrossfade(bool on);
    qreal crossfadeSeconds() const { return m_crossfadeSeconds; }
    void setCrossfadeSeconds(qreal s);
    QVariantList outputDevices() const;
    QString outputDevice() const { return m_outputDevice; }
    void setOutputDevice(const QString &id);
    int replayGain() const { return m_replayGain; }
    void setReplayGain(int mode);
    qreal currentReplayGain() const;
    bool equalizer() const { return m_equalizer; }
    void setEqualizer(bool on);
    QVariantList equalizerGains() const;
    QString equalizerPreset() const { return m_equalizerPreset; }
    void setEqualizerPreset(const QString &name);
    QStringList equalizerPresets() const;
    /// Moves one band (0 = 31 Hz); the preset becomes "custom".
    Q_INVOKABLE void setEqualizerGain(int band, qreal db);
    /// See AudioEngine::setReplayGainLookup; set once at startup.
    void setReplayGainLookup(std::function<ReplayGainTags(const QString &)> lookup);
    bool shuffle() const { return m_shuffle; }
    void setShuffle(bool on);
    RepeatMode repeat() const { return m_repeat; }
    void setRepeat(RepeatMode mode);
    /// off → all → one → off (the player-bar button).
    Q_INVOKABLE void cycleRepeat();

    /// tracks: list of { path, title, artist, album } maps (see Library::tracksForAlbum).
    /// startIndex -1 means "from the top": the first song, or a random one when
    /// shuffle is on (the album and playlist play buttons).
    Q_INVOKABLE void playTracks(const QVariantList &tracks, int startIndex = -1);
    Q_INVOKABLE void playNext(const QVariantList &tracks);   ///< insert right after the current song
    Q_INVOKABLE void addToQueue(const QVariantList &tracks); ///< append to the end
    Q_INVOKABLE void jumpTo(int index);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void clearUpcoming();
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seekFraction(qreal fraction);
    Q_INVOKABLE void seekBy(qint64 ms);
    /// Mutes, or restores the volume from before muting.
    Q_INVOKABLE void toggleMute();

signals:
    void playingChanged();
    void currentChanged();
    void positionChanged();
    void queueChanged();
    void volumeChanged();
    void crossfadeChanged();
    void outputDevicesChanged();
    void replayGainChanged();
    void equalizerChanged();
    void shuffleChanged();
    void repeatChanged();
    /// Emitted by playNext/addToQueue, for UI feedback.
    void queued(int count, bool next);

private:
    void playIndex(int index, bool autoplay = true);
    void startQueuePaused(const QVariantList &tracks);
    /// Replaces the queue and starts at `start` (-1 = from the top), in
    /// shuffled order when shuffle is on.
    void setQueue(const QVariantList &tracks, int start, bool autoplay);
    /// The song after the current one in play order, wrapping around when
    /// repeat is on (`manual`: the next button, which also wraps under
    /// repeat one); -1 for none.
    int nextIndex(bool manual = false) const;
    /// Reorders the queue: entry i becomes old entry perm[i].
    void reorder(const QList<int> &perm, int newIndex);
    void shuffleQueue();
    void unshuffleQueue();
    void stopAll();
    void updateNext();
    void applyVolume();
    void applyCrossfade();
    void applyEqualizer();
    /// Whether queue entry `index` plays as part of its album: shuffle is off
    /// and the song before or after it is from the same album.
    bool inAlbum(int index) const;

    AudioEngine *m_engine;
    QTimer m_positionTimer;
    QVariantList m_queue;
    /// Each queue entry's place in the original (unshuffled) order, parallel
    /// to m_queue. Gaps are fine; only the ordering matters.
    QList<int> m_order;
    int m_index = -1;
    bool m_shuffle = false;
    RepeatMode m_repeat = RepeatOff;

    qreal m_volume = 1.0;
    qreal m_globalVolume = 1.0;
    qreal m_unmutedVolume = 0;
    bool m_crossfade = false;
    qreal m_crossfadeSeconds = 2.0;
    QString m_outputDevice;
    int m_replayGain = 0;
    bool m_equalizer = false;
    std::array<float, 10> m_equalizerGains{};
    QString m_equalizerPreset;
};
