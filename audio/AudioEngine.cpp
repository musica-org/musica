#include "audio/AudioEngine.h"

#include <QAudioSink>
#include <QIODevice>
#include <QMediaDevices>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>
#include <vector>

// Sequential device that the sink pulls PCM from.
class PcmStream : public QIODevice
{
public:
    explicit PcmStream(AudioEngine *engine) : QIODevice(engine), m_engine(engine) {}
    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return 1 << 20; } // always "ready": underruns are filled with silence

protected:
    qint64 readData(char *data, qint64 maxSize) override { return m_engine->readPcm(data, maxSize); }
    qint64 writeData(const char *, qint64) override { return -1; }

private:
    AudioEngine *m_engine;
};

namespace {
constexpr int kChannels = 2;
constexpr qsizetype kFloatFrame = qsizetype(sizeof(float)) * kChannels;
} // namespace

AudioEngine::AudioEngine(QObject *parent)
    : QObject(parent), m_devices(new QMediaDevices(this)),
      m_cur(std::make_unique<Slot>()), m_next(std::make_unique<Slot>())
{
    m_device = QMediaDevices::defaultAudioOutput();
    setupOutput();
    // Devices plugged in or out, or a new system default.
    connect(m_devices, &QMediaDevices::audioOutputsChanged, this, &AudioEngine::updateDevice);
}

AudioEngine::~AudioEngine()
{
    m_sink->stop();
    stopDecoder();
}

void AudioEngine::setupOutput()
{
    m_format = m_device.preferredFormat();
    if (m_format.sampleRate() <= 0)
        m_format.setSampleRate(48000);
    m_format.setChannelCount(kChannels);
    m_format.setSampleFormat(QAudioFormat::Float);
    m_int16Output = false;
    if (!m_device.isNull() && !m_device.isFormatSupported(m_format)) {
        m_format.setSampleFormat(QAudioFormat::Int16);
        m_int16Output = true;
    }
    m_bytesPerFrame = m_format.bytesPerFrame();
    {
        std::lock_guard lock(m_mutex);
        m_eqDirty = true; // the filters depend on the sample rate
    }

    delete m_sink;
    m_sink = new QAudioSink(m_device, m_format, this);
    m_sink->setVolume(m_volume);
    if (!m_stream) {
        m_stream = new PcmStream(this);
        m_stream->open(QIODevice::ReadOnly);
    }
}

void AudioEngine::setPreferredDevice(const QByteArray &id)
{
    m_preferredId = id;
    updateDevice();
}

void AudioEngine::updateDevice()
{
    QAudioDevice wanted = QMediaDevices::defaultAudioOutput();
    if (!m_preferredId.isEmpty()) {
        const QList<QAudioDevice> outputs = QMediaDevices::audioOutputs();
        for (const QAudioDevice &d : outputs)
            if (d.id() == m_preferredId)
                wanted = d;
    }
    if (wanted.id() == m_device.id())
        return;

    // Rebuild the output on the new device and carry on where we were. The
    // device may use another sample rate, so the songs are reopened.
    QString path, next;
    {
        std::lock_guard lock(m_mutex);
        path = m_cur->open ? m_cur->path : QString();
        next = m_nextRequest;
    }
    const qint64 pos = positionMs();
    const bool wasPlaying = m_playing;

    m_sink->stop();
    stopDecoder();
    m_device = wanted;
    setupOutput();

    m_playing = false;
    if (!path.isEmpty() && load(path)) {
        seek(pos);
        setNext(next);
        if (wasPlaying)
            play();
    }
}

void AudioEngine::setVolume(qreal linear)
{
    m_volume = std::clamp(linear, 0.0, 1.0);
    m_sink->setVolume(m_volume);
}

void AudioEngine::setReplayGainMode(ReplayGainMode mode)
{
    std::lock_guard lock(m_mutex);
    m_replayGainMode = mode;
    updateGain(*m_cur);
    updateGain(*m_next);
}

void AudioEngine::setReplayGainLookup(ReplayGainLookup lookup)
{
    std::lock_guard lock(m_mutex);
    m_replayGainLookup = std::move(lookup);
}

ReplayGainTags AudioEngine::replayGainFor(const Decoder &decoder, const QString &path) const
{
    ReplayGainTags rg = decoder.replayGain();
    if (std::isnan(rg.trackGain) && std::isnan(rg.albumGain) && m_replayGainLookup)
        rg = m_replayGainLookup(path);
    return rg;
}

void AudioEngine::updateGain(Slot &slot) const
{
    const ReplayGainTags &rg = slot.replayGain;
    double db = NAN, peak = NAN;
    const bool album = m_replayGainMode == ReplayGainAlbum
                       || (m_replayGainMode == ReplayGainGlobal && slot.inAlbum);
    if (album && !std::isnan(rg.albumGain)) {
        db = rg.albumGain;
        peak = rg.albumPeak;
    } else if (m_replayGainMode != ReplayGainOff) {
        // Track mode, or album mode on a song without an album gain; and
        // the other way round.
        db = !std::isnan(rg.trackGain) ? rg.trackGain : rg.albumGain;
        peak = !std::isnan(rg.trackGain) ? rg.trackPeak : rg.albumPeak;
    }
    if (std::isnan(db)) {
        slot.gain = 1.0f;
        slot.gainDb = NAN;
        return;
    }
    double linear = std::pow(10.0, db / 20.0);
    if (peak > 0 && linear * peak > 1.0)
        linear = 1.0 / peak; // keep the loudest sample under full scale
    slot.gain = float(linear);
    slot.gainDb = 20.0 * std::log10(linear);
}

double AudioEngine::currentReplayGainDb() const
{
    std::lock_guard lock(m_mutex);
    return m_cur->open ? m_cur->gainDb : NAN;
}

void AudioEngine::setEqualizer(bool enabled, const std::array<float, kEqBands> &gainsDb)
{
    std::lock_guard lock(m_mutex);
    m_eqEnabled = enabled;
    m_eqGains = gainsDb;
    m_eqDirty = true;
}

void AudioEngine::Equalizer::design(bool enabled, const std::array<float, kEqBands> &gainsDb,
                                    int sampleRate)
{
    const bool wasActive = active;
    active = enabled && std::any_of(gainsDb.begin(), gainsDb.end(), [](float g) { return g != 0.0f; });
    if (!active)
        return;
    if (!wasActive)
        for (Band &b : bands) // stale state from the last time it was on
            for (int c = 0; c < kChannels; ++c)
                b.z1[c] = b.z2[c] = 0.0;

    // Peaking EQ from the RBJ Audio EQ Cookbook, one octave wide (Q = √2).
    // The state (z1, z2) is kept, so moving a slider doesn't click.
    const double q = std::numbers::sqrt2;
    float maxBoost = 0;
    for (int i = 0; i < kEqBands; ++i) {
        Band &b = bands[size_t(i)];
        const double f = kEqFrequencies[size_t(i)];
        const float g = gainsDb[size_t(i)];
        maxBoost = std::max(maxBoost, g);
        if (g == 0.0f || f >= sampleRate * 0.45) { // flat, or too close to Nyquist
            b.b0 = 1, b.b1 = b.b2 = b.a1 = b.a2 = 0;
            continue;
        }
        const double A = std::pow(10.0, g / 40.0);
        const double w0 = 2 * std::numbers::pi * f / sampleRate;
        const double alpha = std::sin(w0) / (2 * q);
        const double cw = std::cos(w0);
        const double a0 = 1 + alpha / A;
        b.b0 = (1 + alpha * A) / a0;
        b.b1 = -2 * cw / a0;
        b.b2 = (1 - alpha * A) / a0;
        b.a1 = -2 * cw / a0;
        b.a2 = (1 - alpha / A) / a0;
    }
    preamp = float(std::pow(10.0, -maxBoost / 20.0));
}

void AudioEngine::Equalizer::process(float *interleaved, qsizetype frames)
{
    for (Band &b : bands) {
        if (b.b0 == 1 && b.b1 == 0 && b.b2 == 0 && b.a1 == 0 && b.a2 == 0)
            continue;
        for (int c = 0; c < kChannels; ++c) {
            double z1 = b.z1[c], z2 = b.z2[c];
            for (qsizetype i = 0; i < frames; ++i) {
                float &s = interleaved[i * kChannels + c];
                const double x = s;
                const double y = b.b0 * x + z1;
                z1 = b.b1 * x - b.a1 * y + z2;
                z2 = b.b2 * x - b.a2 * y;
                s = float(y);
            }
            b.z1[c] = z1;
            b.z2[c] = z2;
        }
    }
    if (preamp != 1.0f)
        for (qsizetype i = 0; i < frames * kChannels; ++i)
            interleaved[i] *= preamp;
}

void AudioEngine::setCrossfadeMs(int ms)
{
    m_crossfadeMs = std::max(0, ms);
    m_cv.notify_all(); // the read-ahead depends on it
}

bool AudioEngine::load(const QString &path, bool inAlbum)
{
    m_sink->stop();
    m_playing = false;
    stopDecoder();

    // The decoder thread is stopped, so the slots can be used directly.
    m_next->reset();
    m_cur->reset();
    m_loaded = m_cur->decoder.open(path, m_format.sampleRate(), kChannels, AV_SAMPLE_FMT_FLT);
    if (!m_loaded) {
        emit errorOccurred(QStringLiteral("Cannot open %1: %2").arg(path, m_cur->decoder.errorString()));
        m_cur->reset();
        return false;
    }
    m_cur->path = path;
    m_cur->buffer.clear();
    m_cur->readOffset = 0;
    m_cur->open = true;
    m_cur->eof = false;
    m_cur->retired = false;
    m_cur->durationMs = m_cur->decoder.durationMs();
    m_cur->replayGain = replayGainFor(m_cur->decoder, path);
    m_cur->inAlbum = inAlbum;
    updateGain(*m_cur);

    m_nextRequest.clear();
    m_seekPending = false;
    m_finishedSent = false;
    m_fading = false;
    m_fadeTotal = 0;
    m_nextConsumed = 0;
    m_framesPlayed = 0;
    m_quit = false;
    startDecoder();
    return true;
}

void AudioEngine::setNext(const QString &path, bool inAlbum)
{
    {
        std::lock_guard lock(m_mutex);
        m_nextRequest = path;
        m_nextInAlbum = inAlbum;
        if (m_next->open && m_next->path == path && m_next->inAlbum != inAlbum) {
            m_next->inAlbum = inAlbum; // already preloaded: only the gain changes
            updateGain(*m_next);
        }
    }
    m_cv.notify_all();
}

void AudioEngine::setCurrentInAlbum(bool inAlbum)
{
    std::lock_guard lock(m_mutex);
    if (m_cur->inAlbum == inAlbum)
        return;
    m_cur->inAlbum = inAlbum;
    updateGain(*m_cur);
}

void AudioEngine::play()
{
    if (!m_loaded)
        return;
    if (m_sink->state() == QAudio::SuspendedState)
        m_sink->resume();
    else if (m_sink->state() == QAudio::StoppedState || m_sink->state() == QAudio::IdleState)
        m_sink->start(m_stream);
    m_playing = true;
}

void AudioEngine::pause()
{
    if (m_sink->state() == QAudio::ActiveState || m_sink->state() == QAudio::IdleState)
        m_sink->suspend();
    m_playing = false;
}

void AudioEngine::stop()
{
    m_sink->stop();
    m_playing = false;
    stopDecoder();
    m_cur->reset();
    m_next->reset();
    m_nextRequest.clear();
    m_loaded = false;
    m_framesPlayed = 0;
}

void AudioEngine::seek(qint64 ms)
{
    if (!m_loaded)
        return;
    {
        std::lock_guard lock(m_mutex);
        const qint64 duration = m_cur->durationMs;
        ms = std::clamp<qint64>(ms, 0, duration > 0 ? duration : ms);
        m_seekPending = true;
        m_seekTarget = ms;
        m_cur->buffer.clear();
        m_cur->readOffset = 0;
        m_cur->eof = false;
        ++m_cur->epoch;
        m_finishedSent = false;
        m_framesPlayed = ms * m_format.sampleRate() / 1000;
        if (m_fading || m_nextConsumed > 0) {
            // Seeking during a crossfade: the next song has to start over.
            m_fading = false;
            m_nextConsumed = 0;
            m_next->retired = true;
        }
    }
    m_cv.notify_all();
}

qint64 AudioEngine::positionMs() const
{
    std::lock_guard lock(m_mutex);
    return m_framesPlayed * 1000 / m_format.sampleRate();
}

qint64 AudioEngine::durationMs() const
{
    std::lock_guard lock(m_mutex);
    return m_cur->open ? m_cur->durationMs : 0;
}

void AudioEngine::startDecoder()
{
    m_quit = false;
    m_thread = std::thread(&AudioEngine::decodeLoop, this);
}

void AudioEngine::stopDecoder()
{
    if (!m_thread.joinable())
        return;
    {
        std::lock_guard lock(m_mutex);
        m_quit = true;
    }
    m_cv.notify_all();
    m_thread.join();
}

void AudioEngine::decodeLoop()
{
    const int rate = m_format.sampleRate();
    QByteArray chunk;

    std::unique_lock lock(m_mutex);
    while (!m_quit) {
        // Keep about a second decoded ahead, and always more than the fade.
        const qsizetype highWater =
            (qsizetype(rate) + qsizetype(rate) * m_crossfadeMs.load() / 1000) * kFloatFrame;

        // (Re)open the next song when it changed, unless it's already fading in.
        if ((m_next->retired || m_nextRequest != m_next->path) && !m_fading && m_nextConsumed == 0) {
            const QString target = m_nextRequest;
            Slot *slot = m_next.get();
            lock.unlock();
            slot->decoder.close();
            const bool ok = !target.isEmpty()
                            && slot->decoder.open(target, rate, kChannels, AV_SAMPLE_FMT_FLT);
            const ReplayGainTags rg = ok ? replayGainFor(slot->decoder, target) : ReplayGainTags{};
            lock.lock();
            slot->path = target; // also on failure, so it isn't retried in a loop
            slot->buffer.clear();
            slot->readOffset = 0;
            slot->open = ok;
            slot->eof = !ok;
            slot->retired = false;
            slot->durationMs = ok ? slot->decoder.durationMs() : 0;
            slot->replayGain = rg;
            slot->inAlbum = m_nextInAlbum;
            updateGain(*slot);
            ++slot->epoch;
            continue;
        }

        if (m_seekPending) {
            const qint64 target = m_seekTarget;
            m_seekPending = false;
            Slot *slot = m_cur.get();
            lock.unlock();
            slot->decoder.seek(target);
            lock.lock();
            continue;
        }

        // Fill the current song first, then preload the next one (each keeps
        // at most `highWater` decoded ahead).
        Slot *slot = nullptr;
        if (m_cur->open && !m_cur->eof && m_cur->buffer.size() - m_cur->readOffset < highWater)
            slot = m_cur.get();
        else if (m_next->open && !m_next->eof
                 && m_next->buffer.size() - m_next->readOffset < highWater)
            slot = m_next.get();
        if (!slot) {
            m_cv.wait(lock);
            continue;
        }

        const quint64 epoch = slot->epoch;
        lock.unlock();
        chunk.clear();
        const bool more = slot->decoder.decodeNext(chunk);
        if (!chunk.isEmpty()) {
            QList<Effect> effects;
            {
                std::lock_guard effectsLock(m_effectsMutex);
                effects = m_effects;
            }
            if (!effects.isEmpty()) {
                if (slot->streamEpoch != epoch) {
                    slot->stream = ++m_streams;
                    slot->streamEpoch = epoch;
                }
                auto *samples = reinterpret_cast<float *>(chunk.data());
                const qsizetype frames = chunk.size() / kFloatFrame;
                for (const Effect &effect : std::as_const(effects))
                    effect(samples, frames, rate, slot->stream);
            }
        }
        lock.lock();

        if (m_quit || slot->epoch != epoch)
            continue; // seeked or reopened meanwhile: the chunk is stale
        if (slot->readOffset > 0 && slot->readOffset > slot->buffer.size() / 2) {
            slot->buffer.remove(0, slot->readOffset);
            slot->readOffset = 0;
        }
        slot->buffer.append(chunk);
        if (!more)
            slot->eof = true;
    }
}

void AudioEngine::emitQueued(void (AudioEngine::*signal)())
{
    QMetaObject::invokeMethod(this, signal, Qt::QueuedConnection);
}

qint64 AudioEngine::readPcm(char *data, qint64 maxSize)
{
    const qsizetype frames = qsizetype(maxSize / m_bytesPerFrame);
    std::vector<float> out(size_t(frames) * kChannels, 0.0f);
    qsizetype produced = 0;
    const qsizetype fadeFrames = qsizetype(m_crossfadeMs.load()) * m_format.sampleRate() / 1000;
    bool redesignEq = false;
    bool eqEnabled = false;
    std::array<float, kEqBands> eqGains{};

    {
        std::lock_guard lock(m_mutex);
        if (m_eqDirty) {
            redesignEq = true;
            eqEnabled = m_eqEnabled;
            eqGains = m_eqGains;
            m_eqDirty = false;
        }
        while (produced < frames && m_cur->open) {
            Slot &cur = *m_cur;
            Slot &next = *m_next;
            const qsizetype curAvail = cur.bufferedFrames();
            const bool nextReady = next.open && !next.retired && next.path == m_nextRequest;
            const bool canFade = fadeFrames > 0 && nextReady && cur.eof;

            if (canFade && (m_fading || curAvail <= fadeFrames) && curAvail > 0) {
                // Crossfade: mix the end of this song with the start of the next.
                if (!m_fading) {
                    m_fading = true;
                    m_fadeTotal = std::max<qsizetype>(curAvail, 1);
                }
                const qsizetype n = std::min(frames - produced, curAvail);
                const qsizetype nextAvail = next.bufferedFrames();
                const float *a = reinterpret_cast<const float *>(cur.buffer.constData() + cur.readOffset);
                const float *b = reinterpret_cast<const float *>(next.buffer.constData() + next.readOffset);
                const float ga = cur.gain, gb = next.gain; // ReplayGain, per song
                float *o = out.data() + produced * kChannels;
                for (qsizetype i = 0; i < n; ++i) {
                    const double t = 1.0 - double(curAvail - i) / double(m_fadeTotal);
                    const float gOut = float(std::cos(t * std::numbers::pi / 2)) * ga;
                    const float gIn = float(std::sin(t * std::numbers::pi / 2)) * gb;
                    for (int c = 0; c < kChannels; ++c) {
                        const float in = i < nextAvail ? b[i * kChannels + c] : 0.0f;
                        o[i * kChannels + c] = a[i * kChannels + c] * gOut + in * gIn;
                    }
                }
                const qsizetype usedNext = std::min(n, nextAvail);
                cur.readOffset += n * kFloatFrame;
                next.readOffset += usedNext * kFloatFrame;
                m_nextConsumed += usedNext;
                m_framesPlayed += n;
                produced += n;
            } else if (curAvail > 0) {
                // Plain playback, stopping exactly where a fade has to begin.
                qsizetype n = std::min(frames - produced, curAvail);
                if (canFade && !m_fading)
                    n = std::min(n, curAvail - fadeFrames);
                const float *src = reinterpret_cast<const float *>(cur.buffer.constData() + cur.readOffset);
                float *dst = out.data() + produced * kChannels;
                if (cur.gain == 1.0f)
                    std::memcpy(dst, src, size_t(n * kFloatFrame));
                else
                    for (qsizetype i = 0; i < n * kChannels; ++i)
                        dst[i] = src[i] * cur.gain;
                cur.readOffset += n * kFloatFrame;
                m_framesPlayed += n;
                produced += n;
            } else if (cur.eof) {
                if (nextReady) {
                    // The next song takes over in the same callback: gapless.
                    std::swap(m_cur, m_next);
                    m_next->retired = true; // the decoder thread closes it
                    m_framesPlayed = m_nextConsumed;
                    m_nextConsumed = 0;
                    m_fading = false;
                    m_nextRequest.clear(); // the Player sets the new next song
                    m_finishedSent = false;
                    emitQueued(&AudioEngine::advanced);
                    continue;
                }
                if (!m_finishedSent) {
                    m_finishedSent = true;
                    emitQueued(&AudioEngine::finished);
                }
                break;
            } else {
                break; // underrun: the decoder hasn't caught up yet
            }
        }
    }
    m_cv.notify_all();

    if (redesignEq)
        m_eq.design(eqEnabled, eqGains, m_format.sampleRate());
    if (m_eq.active)
        m_eq.process(out.data(), frames);

    // Rest of the buffer (underrun or end) stays silent.
    if (m_int16Output) {
        auto *dst = reinterpret_cast<qint16 *>(data);
        for (size_t i = 0; i < out.size(); ++i)
            dst[i] = qint16(std::lround(std::clamp(out[i], -1.0f, 1.0f) * 32767.0f));
    } else {
        // ReplayGain and the equalizer can push past full scale: clip here
        // rather than let the device wrap or distort unpredictably.
        for (float &s : out)
            s = std::clamp(s, -1.0f, 1.0f);
        std::memcpy(data, out.data(), out.size() * sizeof(float));
    }
    return frames * m_bytesPerFrame;
}

void AudioEngine::setEffects(const QList<Effect> &effects)
{
    std::lock_guard lock(m_effectsMutex);
    m_effects = effects;
}
