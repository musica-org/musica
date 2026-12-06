#include "audio/Loudness.h"

#include "audio/Decoder.h"

#include <algorithm>
#include <vector>

namespace Loudness {

namespace {

constexpr int kRate = 48000;       // decoded at this rate, so the filter below is exact
constexpr int kStep = kRate / 10;  // 100 ms: blocks are 400 ms with 75% overlap

/// One biquad, direct form I, per channel.
struct Biquad
{
    double b0, b1, b2, a1, a2;
    double x1[2] = {}, x2[2] = {}, y1[2] = {}, y2[2] = {};
    double run(int c, double x)
    {
        const double y = b0 * x + b1 * x1[c] + b2 * x2[c] - a1 * y1[c] - a2 * y2[c];
        x2[c] = x1[c], x1[c] = x;
        y2[c] = y1[c], y1[c] = y;
        return y;
    }
};

double toLufs(double meanSquare)
{
    return -0.691 + 10.0 * std::log10(meanSquare);
}

} // namespace

Measurement measure(const QString &path, const std::atomic<bool> *cancel)
{
    Decoder decoder;
    if (!decoder.open(path, kRate, 2, AV_SAMPLE_FMT_FLT))
        return {};
    // A mono file comes out on both channels at -3 dB each (FFmpeg's
    // resampler keeps the power), so summing both gives BS.1770's mono value.
    constexpr int channels = 2;

    // K-weighting at 48 kHz (ITU-R BS.1770-4, table 1 and 2): a high shelf
    // for the head's effect, then a high-pass (RLB).
    Biquad shelf{1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585};
    Biquad highPass{1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621};

    std::vector<double> steps; // weighted energy of each 100 ms step
    double stepEnergy = 0;
    int stepFill = 0;
    float peak = 0;
    QByteArray chunk;
    bool more = true;
    while (more) {
        if (cancel && cancel->load())
            return {};
        chunk.clear();
        more = decoder.decodeNext(chunk);
        const auto *s = reinterpret_cast<const float *>(chunk.constData());
        const qsizetype frames = chunk.size() / qsizetype(2 * sizeof(float));
        for (qsizetype i = 0; i < frames; ++i) {
            for (int c = 0; c < 2; ++c)
                peak = std::max(peak, std::abs(s[i * 2 + c]));
            for (int c = 0; c < channels; ++c) {
                const double y = highPass.run(c, shelf.run(c, s[i * 2 + c]));
                stepEnergy += y * y;
            }
            if (++stepFill == kStep) {
                steps.push_back(stepEnergy);
                stepEnergy = 0;
                stepFill = 0;
            }
        }
    }

    // 400 ms blocks (4 steps), each step starting one.
    std::vector<double> blocks;
    for (size_t i = 0; i + 4 <= steps.size(); ++i)
        blocks.push_back((steps[i] + steps[i + 1] + steps[i + 2] + steps[i + 3]) / (4.0 * kStep));
    if (blocks.empty())
        return {NAN, double(peak)}; // shorter than 400 ms

    // Gating: drop blocks under -70 LUFS (silence), then those more than 10 LU
    // under the loudness of what's left.
    auto meanOver = [&](double threshold) {
        double sum = 0;
        int n = 0;
        for (double b : blocks)
            if (b > 0 && toLufs(b) > threshold)
                sum += b, ++n;
        return n ? sum / n : 0.0;
    };
    const double absolute = meanOver(-70.0);
    if (absolute <= 0)
        return {NAN, double(peak)}; // silent
    const double integrated = meanOver(toLufs(absolute) - 10.0);
    return {toLufs(integrated), double(peak)};
}

} // namespace Loudness
