#pragma once

#include <QByteArray>
#include <QString>

extern "C" {
#include <libavutil/samplefmt.h>
}

#include <cmath>

struct AVFormatContext;
struct AVCodecContext;
struct AVPacket;
struct AVFrame;
struct SwrContext;

/// A song's ReplayGain tags, in dB relative to ReplayGain's -18 LUFS
/// reference (NaN = not tagged). Peaks are linear, 1.0 = full scale.
struct ReplayGainTags
{
    double trackGain = NAN;
    double trackPeak = NAN;
    double albumGain = NAN;
    double albumPeak = NAN;
};

/// Decodes one audio file with FFmpeg and converts it to a fixed
/// interleaved output format (sample rate / channels / sample format).
/// Not thread-safe: use from a single thread at a time.
class Decoder
{
public:
    Decoder() = default;
    ~Decoder();
    Decoder(const Decoder &) = delete;
    Decoder &operator=(const Decoder &) = delete;

    bool open(const QString &path, int outRate, int outChannels, AVSampleFormat outFormat);
    void close();
    bool isOpen() const { return m_fmt != nullptr; }

    /// Appends the next decoded chunk to `out`. Returns false at end of stream or on error.
    bool decodeNext(QByteArray &out);
    bool seek(qint64 ms);

    qint64 durationMs() const { return m_durationMs; }
    /// Read when the file is opened.
    ReplayGainTags replayGain() const { return m_replayGain; }
    QString errorString() const { return m_error; }

private:
    bool convertFrame(QByteArray &out);

    AVFormatContext *m_fmt = nullptr;
    AVCodecContext *m_codec = nullptr;
    AVPacket *m_packet = nullptr;
    AVFrame *m_frame = nullptr;
    SwrContext *m_swr = nullptr;
    int m_stream = -1;
    bool m_flushing = false;

    int m_outRate = 48000;
    int m_outChannels = 2;
    AVSampleFormat m_outFormat = AV_SAMPLE_FMT_FLT;

    qint64 m_durationMs = 0;
    ReplayGainTags m_replayGain;
    QString m_error;
};
