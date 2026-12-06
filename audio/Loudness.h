#pragma once

#include <QString>

#include <atomic>
#include <cmath>

/// Measures how loud a song is, for ReplayGain on files that carry no tags.
namespace Loudness {

struct Measurement
{
    double lufs = NAN; ///< integrated loudness (EBU R128 / ITU-R BS.1770-4); NaN = not measurable
    double peak = NAN; ///< sample peak, 1.0 = full scale
};

/// ReplayGain 2.0's reference: a song this loud gets 0 dB.
constexpr double kReferenceLufs = -18.0;

/// Decodes the whole file and measures it. Takes about as long as decoding
/// (well under a second for a typical song). Returns early, unmeasured, when
/// `cancel` becomes true.
Measurement measure(const QString &path, const std::atomic<bool> *cancel = nullptr);

} // namespace Loudness
