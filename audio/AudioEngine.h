#pragma once

#include "audio/Decoder.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QObject>

#include <array>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

class QAudioSink;
class QMediaDevices;
class PcmStream;

/// Owns the audio output. A worker thread decodes the current file, and the
/// next one ahead of time, into bounded float PCM buffers; QAudioSink pulls
/// from them through PcmStream.
///
/// - Gapless: when the current song's buffer runs out, the next song continues
///   in the same audio callback, with no silence in between.
/// - Crossfade: over the last `crossfadeMs` of a song, it fades out while the
///   next song fades in (equal-power curve, so loudness stays even).
/// - ReplayGain: each song is scaled by its own gain while mixing, so it also
///   holds during a crossfade.
/// - Equalizer: 10 peaking filters on the mixed output.
/// - Effects (plugins' audio effects): run on the decoder thread, on each
///   song's blocks as they are decoded, before they are buffered.
/// - Everything is decoded to interleaved stereo float at the device rate, and
///   converted to 16-bit at the very end if the device needs it.
class AudioEngine : public QObject
{
    Q_OBJECT
public:
    /// Global: album gain for a song played as part of its album (see
    /// load()/setNext()'s `inAlbum`), track gain otherwise.
    enum ReplayGainMode { ReplayGainOff, ReplayGainTrack, ReplayGainAlbum, ReplayGainGlobal };
    static constexpr int kEqBands = 10;
    /// Band centres in Hz: 31 Hz … 16 kHz, an octave apart.
    static constexpr std::array<float, kEqBands> kEqFrequencies{31.25f, 62.5f, 125, 250, 500,
                                                                1000, 2000, 4000, 8000, 16000};

    explicit AudioEngine(QObject *parent = nullptr);
    ~AudioEngine() override;

    /// Loads `path` as the current song (paused). Clears the preloaded next song.
    /// `inAlbum`: played as part of its album, for ReplayGainGlobal.
    bool load(const QString &path, bool inAlbum = false);
    /// The song to play after the current one ("" = none), preloaded for
    /// gapless playback and crossfade.
    void setNext(const QString &path, bool inAlbum = false);
    /// The current song's `inAlbum` changed (e.g. shuffle was turned on).
    void setCurrentInAlbum(bool inAlbum);
    void play();
    void pause();
    void stop();
    void seek(qint64 ms);

    void setVolume(qreal linear);        ///< 0..1
    void setCrossfadeMs(int ms);         ///< 0 = gapless, no fade
    /// Device id ("" = follow the system default). Falls back to the default if
    /// the device isn't connected, and switches back when it returns.
    void setPreferredDevice(const QByteArray &id);
    /// Applies at once, also to the song playing.
    void setReplayGainMode(ReplayGainMode mode);
    /// Gains for songs without ReplayGain tags (e.g. measured by the library).
    /// Called from the decoder thread too, so it must be thread-safe.
    using ReplayGainLookup = std::function<ReplayGainTags(const QString &path)>;
    void setReplayGainLookup(ReplayGainLookup lookup);
    /// `gainsDb`: one per band, -12..12. Off, or all 0, skips the filters.
    void setEqualizer(bool enabled, const std::array<float, kEqBands> &gainsDb);

    /// An audio effect: changes `frames` frames of interleaved stereo float at
    /// `rate` in place. `stream` is the same for the blocks of one song played
    /// on from one point, and changes for another song or after a seek (for
    /// effects that keep state, like filters). Runs on the decoder thread.
    using Effect = std::function<void(float *interleaved, qsizetype frames, int rate, quint64 stream)>;
    /// The effects, in order. Heard after what is already decoded ahead
    /// (about a second).
    void setEffects(const QList<Effect> &effects);

    bool isPlaying() const { return m_playing; }
    qint64 positionMs() const;
    qint64 durationMs() const;
    /// The ReplayGain applied to the current song, in dB (after the peak
    /// limit); NaN when it has no tags or ReplayGain is off.
    double currentReplayGainDb() const;

signals:
    /// The preloaded next song took over (gapless or after a crossfade).
    void advanced();
    /// The current song ended and there was no next song.
    void finished();
    void errorOccurred(const QString &message);

private:
    friend class PcmStream;

    struct Slot
    {
        Decoder decoder;
        QString path;
        QByteArray buffer; ///< interleaved stereo float
        qsizetype readOffset = 0;
        bool open = false;
        bool eof = false;
        bool retired = false; ///< finished song, waiting for the thread to close it
        quint64 epoch = 0;    ///< bumped on seek/reopen; stale decoded chunks are dropped
        qint64 durationMs = 0;
        ReplayGainTags replayGain; ///< copied from the decoder when opened
        float gain = 1.0f;         ///< linear ReplayGain factor
        double gainDb = NAN;       ///< the same in dB; NaN = none applied
        bool inAlbum = false;      ///< played as part of its album (ReplayGainGlobal)
        // Decoder thread only: the Effect stream id, and the epoch it's for.
        quint64 stream = 0;
        quint64 streamEpoch = ~quint64(0);
        qsizetype bufferedFrames() const { return (buffer.size() - readOffset) / qsizetype(sizeof(float) * 2); }
        void reset()
        {
            decoder.close();
            path.clear();
            buffer.clear();
            readOffset = 0;
            open = eof = retired = false;
            durationMs = 0;
            replayGain = {};
            gain = 1.0f;
            gainDb = NAN;
            inAlbum = false;
            ++epoch;
        }
    };

    /// One peaking filter per band, per channel (transposed direct form II).
    struct Equalizer
    {
        struct Band
        {
            double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
            double z1[2] = {}, z2[2] = {};
        };
        std::array<Band, kEqBands> bands;
        float preamp = 1.0f; ///< lowers the output by the largest boost
        bool active = false;
        void design(bool enabled, const std::array<float, kEqBands> &gainsDb, int sampleRate);
        void process(float *interleaved, qsizetype frames);
    };

    /// The file's tags, or the lookup's values when it has none.
    ReplayGainTags replayGainFor(const Decoder &decoder, const QString &path) const;
    /// Sets the slot's gain from its tags and m_replayGainMode (under m_mutex).
    void updateGain(Slot &slot) const;
    qint64 readPcm(char *data, qint64 maxSize);
    void decodeLoop();
    void startDecoder();
    void stopDecoder();
    void setupOutput();
    void updateDevice();
    void emitQueued(void (AudioEngine::*signal)());

    QMediaDevices *m_devices = nullptr;
    QByteArray m_preferredId;
    QAudioDevice m_device;
    QAudioFormat m_format;
    bool m_int16Output = false;
    int m_bytesPerFrame = 8;
    QAudioSink *m_sink = nullptr;
    PcmStream *m_stream = nullptr;
    qreal m_volume = 1.0;

    std::thread m_thread;
    mutable std::mutex m_mutex;
    std::condition_variable m_cv;

    // Guarded by m_mutex
    std::unique_ptr<Slot> m_cur;
    std::unique_ptr<Slot> m_next;
    QString m_nextRequest;
    bool m_nextInAlbum = false;
    bool m_quit = false;
    bool m_seekPending = false;
    qint64 m_seekTarget = 0;
    bool m_finishedSent = false;
    bool m_fading = false;
    qsizetype m_fadeTotal = 0;      ///< frames of the current song the fade spans
    qsizetype m_nextConsumed = 0;   ///< frames of the next song already played (fading in)
    qint64 m_framesPlayed = 0;
    std::atomic<int> m_crossfadeMs{0};
    ReplayGainMode m_replayGainMode = ReplayGainOff;
    ReplayGainLookup m_replayGainLookup; ///< set once at startup
    bool m_eqEnabled = false;
    std::array<float, kEqBands> m_eqGains{};
    bool m_eqDirty = true; ///< the audio thread redesigns the filters

    // Audio thread only
    Equalizer m_eq;

    std::mutex m_effectsMutex;
    QList<Effect> m_effects; ///< guarded by m_effectsMutex
    // Decoder thread only
    quint64 m_streams = 0; ///< last Effect stream id given out

    bool m_playing = false;
    bool m_loaded = false;
};
