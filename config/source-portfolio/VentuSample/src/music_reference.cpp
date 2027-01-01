#include "music_reference.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace ventu {
namespace {

constexpr double kPi = 3.14159265358979323846;

double clamp01(double value) noexcept {
    return std::clamp(value, 0.0, 1.0);
}

double median(std::vector<double> values) {
    if (values.empty()) return 0.0;
    const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2u);
    std::nth_element(values.begin(), middle, values.end());
    if ((values.size() & 1u) != 0u) return *middle;
    const auto lower = std::max_element(values.begin(), middle);
    return (*lower + *middle) * 0.5;
}

} // namespace

MusicReferenceProfile analyzeMusicReference(const AudioBuffer& audio) {
    MusicReferenceProfile result;
    if ((audio.channels != 1 && audio.channels != 2) || audio.sampleRate < 8000
        || audio.sampleRate > 384000 || audio.samples.empty()
        || (audio.samples.size() % static_cast<std::size_t>(audio.channels)) != 0u) {
        result.error = "Reference must be a non-empty mono or stereo PCM buffer at 8–384 kHz.";
        return result;
    }

    result.frames = audio.frames();
    result.durationSeconds = static_cast<double>(result.frames) / audio.sampleRate;
    if (result.frames < static_cast<std::size_t>(audio.sampleRate / 2)) {
        result.error = "Reference is too short; provide at least 0.5 seconds of audio.";
        return result;
    }

    const std::size_t channels = static_cast<std::size_t>(audio.channels);
    double sumSquares = 0.0;
    double peak = 0.0;
    double lowEnergy = 0.0;
    double midEnergy = 0.0;
    double highEnergy = 0.0;
    double midSignalEnergy = 0.0;
    double sideSignalEnergy = 0.0;

    const double lowAlpha = 1.0 - std::exp(-2.0 * kPi * 140.0 / audio.sampleRate);
    const double midAlpha = 1.0 - std::exp(-2.0 * kPi * 2500.0 / audio.sampleRate);
    double lowState = 0.0;
    double midState = 0.0;

    for (std::size_t frame = 0; frame < result.frames; ++frame) {
        const std::size_t base = frame * channels;
        const double left = audio.samples[base];
        const double right = audio.channels == 2 ? audio.samples[base + 1u] : left;
        if (!std::isfinite(left) || !std::isfinite(right)) {
            result.error = "Reference contains a non-finite audio sample.";
            return result;
        }
        peak = std::max(peak, std::max(std::abs(left), std::abs(right)));
        sumSquares += left * left + (audio.channels == 2 ? right * right : 0.0);
        const double mono = (left + right) * 0.5;
        lowState += lowAlpha * (mono - lowState);
        midState += midAlpha * (mono - midState);
        const double low = lowState;
        const double mid = midState - lowState;
        const double high = mono - midState;
        lowEnergy += low * low;
        midEnergy += mid * mid;
        highEnergy += high * high;
        const double midSignal = (left + right) * 0.5;
        const double sideSignal = (left - right) * 0.5;
        midSignalEnergy += midSignal * midSignal;
        sideSignalEnergy += sideSignal * sideSignal;
    }

    const double denominator = static_cast<double>(result.frames) * channels;
    result.peak = peak;
    result.rms = std::sqrt(sumSquares / denominator);
    const double bandTotal = lowEnergy + midEnergy + highEnergy;
    if (bandTotal > 1.0e-18) {
        result.lowBandPercent = 100.0 * lowEnergy / bandTotal;
        result.midBandPercent = 100.0 * midEnergy / bandTotal;
        result.highBandPercent = 100.0 * highEnergy / bandTotal;
    }
    const double stereoTotal = midSignalEnergy + sideSignalEnergy;
    if (audio.channels == 2 && stereoTotal > 1.0e-18) {
        result.stereoWidthPercent = 100.0 * sideSignalEnergy / stereoTotal;
    }

    // A 5 ms RMS envelope exposes attacks while keeping the analyser linear
    // in input size and bounded in memory.
    const std::size_t hop = std::max<std::size_t>(
        1u, static_cast<std::size_t>(audio.sampleRate / 200));
    const std::size_t blocks = (result.frames + hop - 1u) / hop;
    std::vector<double> envelope;
    envelope.reserve(blocks);
    double previousRms = 0.0;
    for (std::size_t block = 0; block < blocks; ++block) {
        const std::size_t begin = block * hop;
        const std::size_t end = std::min(result.frames, begin + hop);
        double blockSquares = 0.0;
        for (std::size_t frame = begin; frame < end; ++frame) {
            const std::size_t base = frame * channels;
            const double left = audio.samples[base];
            const double right = audio.channels == 2 ? audio.samples[base + 1u] : left;
            const double mono = (left + right) * 0.5;
            blockSquares += mono * mono;
        }
        const double blockRms = std::sqrt(blockSquares / static_cast<double>(end - begin));
        envelope.push_back(std::max(0.0, blockRms - previousRms * 0.88));
        previousRms = blockRms;
    }

    const double maximumOnset = envelope.empty()
        ? 0.0 : *std::max_element(envelope.begin(), envelope.end());
    const double meanOnset = envelope.empty()
        ? 0.0 : std::accumulate(envelope.begin(), envelope.end(), 0.0)
            / static_cast<double>(envelope.size());
    const double threshold = std::max(maximumOnset * 0.16, meanOnset * 2.5);
    const std::size_t minimumPeakDistance = std::max<std::size_t>(
        2u, static_cast<std::size_t>(0.045 * audio.sampleRate / static_cast<double>(hop)));
    std::vector<std::size_t> onsetFrames;
    std::size_t lastPeak = 0u;
    bool hasPeak = false;
    for (std::size_t index = 1u; index + 1u < envelope.size(); ++index) {
        const bool localPeak = envelope[index] >= envelope[index - 1u]
            && envelope[index] > envelope[index + 1u];
        if (!localPeak || envelope[index] < threshold) continue;
        if (hasPeak && index - lastPeak < minimumPeakDistance) {
            if (envelope[index] > envelope[lastPeak]) {
                onsetFrames.back() = index * hop;
                lastPeak = index;
            }
            continue;
        }
        onsetFrames.push_back(index * hop);
        lastPeak = index;
        hasPeak = true;
    }

    result.transientPerSecond = result.durationSeconds > 0.0
        ? static_cast<double>(onsetFrames.size()) / result.durationSeconds : 0.0;
    result.recommendedDensityPercent = static_cast<int>(std::lround(
        std::clamp(20.0 + result.transientPerSecond * 7.0, 20.0, 90.0)));

    const double hopSeconds = static_cast<double>(hop) / audio.sampleRate;
    const int minimumLag = std::max(1, static_cast<int>(std::ceil(60.0 / (190.0 * hopSeconds))));
    const int maximumLag = static_cast<int>(std::floor(60.0 / (60.0 * hopSeconds)));
    double bestScore = 0.0;
    int bestLag = 0;
    if (envelope.size() > static_cast<std::size_t>(maximumLag * 3)) {
        for (int lag = minimumLag; lag <= maximumLag; ++lag) {
            double cross = 0.0;
            double leftEnergy = 0.0;
            double rightEnergy = 0.0;
            for (std::size_t index = static_cast<std::size_t>(lag);
                 index < envelope.size(); ++index) {
                const double left = envelope[index];
                const double right = envelope[index - static_cast<std::size_t>(lag)];
                cross += left * right;
                leftEnergy += left * left;
                rightEnergy += right * right;
            }
            const double normalizer = std::sqrt(leftEnergy * rightEnergy);
            const double score = normalizer > 1.0e-18 ? cross / normalizer : 0.0;
            if (score > bestScore + 0.015) {
                bestScore = score;
                bestLag = lag;
            }
        }
    }
    if (bestLag > 0 && bestScore >= 0.12) {
        const double beatSeconds = static_cast<double>(bestLag) * hopSeconds;
        result.estimatedBpm = std::clamp(
            static_cast<int>(std::lround(60.0 / beatSeconds)), 60, 190);
        result.bpmConfidence = clamp01((bestScore - 0.08) / 0.82);
    }

    // Swing is reported only when enough attacks occupy the late-eighth window.
    if (result.estimatedBpm > 0 && onsetFrames.size() >= 6u) {
        const double beatFrames = 60.0 * audio.sampleRate / result.estimatedBpm;
        const double origin = static_cast<double>(onsetFrames.front());
        std::vector<double> lateEighths;
        for (const std::size_t frame : onsetFrames) {
            double phase = std::fmod(static_cast<double>(frame) - origin, beatFrames);
            if (phase < 0.0) phase += beatFrames;
            const double phaseBeats = phase / beatFrames;
            if (phaseBeats >= 0.43 && phaseBeats <= 0.70) lateEighths.push_back(phaseBeats);
        }
        if (lateEighths.size() >= 3u) {
            const double medianPhase = median(std::move(lateEighths));
            result.estimatedSwingPercent = std::clamp(
                50 + static_cast<int>(std::lround((medianPhase - 0.5) * 100.0)), 50, 68);
            result.swingDetected = true;
        }
    }

    result.valid = true;
    return result;
}

Parameters applyMusicReference(const MusicReferenceProfile& reference,
                               const Parameters& current,
                               int influencePercent) noexcept {
    Parameters result = current;
    if (!reference.valid) return result;
    const double influence = static_cast<double>(std::clamp(influencePercent, 0, 100)) / 100.0;
    if (influence <= 0.0) return result;

    const auto blendInteger = [influence](int from, int to, double confidence) {
        const double amount = influence * clamp01(confidence);
        return static_cast<int>(std::lround(
            static_cast<double>(from) * (1.0 - amount) + static_cast<double>(to) * amount));
    };
    if (reference.estimatedBpm >= 60 && reference.estimatedBpm <= 190
        && reference.bpmConfidence >= 0.12) {
        result.bpm = blendInteger(current.bpm, reference.estimatedBpm, reference.bpmConfidence);
    }
    if (reference.swingDetected) {
        result.swingPercent = blendInteger(current.swingPercent,
            std::clamp(reference.estimatedSwingPercent, 50, 68), reference.bpmConfidence);
    }
    if (reference.transientPerSecond > 0.0) {
        result.densityPercent = blendInteger(current.densityPercent,
            std::clamp(reference.recommendedDensityPercent, 0, 100),
            std::max(0.25, reference.bpmConfidence));
    }
    return result;
}

} // namespace ventu
