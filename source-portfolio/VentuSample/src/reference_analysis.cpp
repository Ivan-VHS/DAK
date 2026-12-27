#include "reference_analysis.hpp"

#include "native_dsp/ventu_audio.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <vector>

namespace ventu {
namespace {

constexpr double kPi = 3.14159265358979323846;

double midiFrequency(int note) {
    return 440.0 * std::pow(2.0, (static_cast<double>(note) - 69.0) / 12.0);
}

double goertzelPower(const AudioBuffer& audio, std::size_t start,
                     std::size_t windowSize, double frequency) {
    const double coefficient = 2.0 * std::cos(
        2.0 * kPi * frequency / static_cast<double>(audio.sampleRate));
    double previous = 0.0;
    double previousPrevious = 0.0;

    for (std::size_t i = 0; i < windowSize; ++i) {
        const std::size_t frame = start + i;
        double mono = static_cast<double>(audio.samples[frame *
            static_cast<std::size_t>(audio.channels)]);
        if (audio.channels == 2) {
            mono = 0.5 * (mono + static_cast<double>(audio.samples[
                frame * 2u + 1u]));
        }
        const double window = 0.5 - 0.5 * std::cos(
            2.0 * kPi * static_cast<double>(i) /
            static_cast<double>(windowSize - 1u));
        const double current = mono * window + coefficient * previous -
            previousPrevious;
        previousPrevious = previous;
        previous = current;
    }

    const double power = previous * previous + previousPrevious * previousPrevious
        - coefficient * previous * previousPrevious;
    return std::max(0.0, power);
}

double profileCorrelation(const std::array<double, 12>& chroma,
                          const std::array<double, 12>& profile,
                          int root) {
    double chromaMean = 0.0;
    double profileMean = 0.0;
    for (std::size_t i = 0; i < chroma.size(); ++i) {
        chromaMean += chroma[i];
        profileMean += profile[(i + 12u - static_cast<std::size_t>(root)) % 12u];
    }
    chromaMean /= 12.0;
    profileMean /= 12.0;

    double numerator = 0.0;
    double chromaPower = 0.0;
    double profilePower = 0.0;
    for (std::size_t i = 0; i < chroma.size(); ++i) {
        const double x = chroma[i] - chromaMean;
        const double y = profile[(i + 12u - static_cast<std::size_t>(root)) % 12u]
            - profileMean;
        numerator += x * y;
        chromaPower += x * x;
        profilePower += y * y;
    }
    const double denominator = std::sqrt(chromaPower * profilePower);
    return denominator > 1.0e-12 ? numerator / denominator : 0.0;
}

bool estimateKey(const AudioBuffer& audio, int& rootNote, Scale& scale,
                 double& confidence) {
    static constexpr std::array<double, 12> majorProfile{
        6.35, 2.23, 3.48, 2.33, 4.38, 4.09,
        2.52, 5.19, 2.39, 3.66, 2.29, 2.88
    };
    static constexpr std::array<double, 12> minorProfile{
        6.33, 2.68, 3.52, 5.38, 2.60, 3.53,
        2.54, 4.75, 3.98, 2.69, 3.34, 3.17
    };

    const std::size_t frames = audio.frames();
    const std::size_t windowSize = std::min<std::size_t>(4096u, frames);
    if (windowSize < 1024u) return false;

    const std::size_t windowCount = std::min<std::size_t>(
        12u, std::max<std::size_t>(1u, frames / windowSize));
    const std::size_t lastStart = frames - windowSize;
    const std::size_t stride = windowCount > 1u
        ? std::max<std::size_t>(1u, lastStart / (windowCount - 1u))
        : 0u;

    std::array<double, 12> chroma{};
    for (std::size_t window = 0; window < windowCount; ++window) {
        const std::size_t start = std::min(lastStart, window * stride);
        for (int note = 45; note <= 84; ++note) {
            const double frequency = midiFrequency(note);
            if (frequency >= static_cast<double>(audio.sampleRate) * 0.48) continue;
            const double power = goertzelPower(audio, start, windowSize, frequency);
            chroma[static_cast<std::size_t>(note % 12)] += power;
        }
    }

    const double total = std::accumulate(chroma.begin(), chroma.end(), 0.0);
    if (total <= 1.0e-12) return false;
    for (double& value : chroma) value /= total;

    struct Candidate {
        double score{-2.0};
        int root{0};
        Scale scale{Scale::NaturalMinor};
    };
    std::array<Candidate, 24> candidates{};
    std::size_t index = 0u;
    for (int root = 0; root < 12; ++root) {
        candidates[index++] = {
            profileCorrelation(chroma, majorProfile, root), root, Scale::Major
        };
        candidates[index++] = {
            profileCorrelation(chroma, minorProfile, root), root, Scale::NaturalMinor
        };
    }
    std::sort(candidates.begin(), candidates.end(),
        [](const Candidate& left, const Candidate& right) {
            return left.score > right.score;
        });

    rootNote = candidates.front().root;
    scale = candidates.front().scale;
    confidence = std::clamp(
        (candidates.front().score - candidates[1].score) * 0.5, 0.0, 1.0);
    return true;
}

void estimateTempo(const AudioBuffer& audio, int& bpm, double& confidence) {
    const std::size_t hop = std::max<std::size_t>(
        1u, static_cast<std::size_t>(audio.sampleRate / 100));
    const std::size_t frames = audio.frames();
    const std::size_t windows = (frames + hop - 1u) / hop;
    if (windows < 100u) return;

    std::vector<double> envelope(windows, 0.0);
    double previousRms = 0.0;
    for (std::size_t window = 0; window < windows; ++window) {
        const std::size_t first = window * hop;
        const std::size_t last = std::min(frames, first + hop);
        double energy = 0.0;
        for (std::size_t frame = first; frame < last; ++frame) {
            double mono = static_cast<double>(audio.samples[
                frame * static_cast<std::size_t>(audio.channels)]);
            if (audio.channels == 2) {
                mono = 0.5 * (mono + static_cast<double>(
                    audio.samples[frame * 2u + 1u]));
            }
            energy += mono * mono;
        }
        const double rms = std::sqrt(energy / static_cast<double>(last - first));
        envelope[window] = std::max(0.0, rms - previousRms);
        previousRms = rms;
    }

    const double mean = std::accumulate(envelope.begin(), envelope.end(), 0.0)
        / static_cast<double>(envelope.size());
    double totalPower = 0.0;
    for (double& value : envelope) {
        value = std::max(0.0, value - mean * 0.35);
        totalPower += value * value;
    }
    if (totalPower <= 1.0e-12) return;

    struct TempoCandidate {
        double score{0.0};
        int bpm{0};
    };
    std::array<TempoCandidate, 131> candidates{};
    std::size_t count = 0u;
    for (int candidateBpm = 60; candidateBpm <= 190; ++candidateBpm) {
        const auto lag = static_cast<std::size_t>(std::llround(
            static_cast<double>(audio.sampleRate) * 60.0 /
            (static_cast<double>(candidateBpm) * static_cast<double>(hop))));
        if (lag < 2u || lag >= windows / 2u) continue;

        double correlation = 0.0;
        double leftPower = 0.0;
        double rightPower = 0.0;
        for (std::size_t i = lag; i < windows; ++i) {
            const double left = envelope[i];
            const double right = envelope[i - lag];
            correlation += left * right;
            leftPower += left * left;
            rightPower += right * right;
        }
        const double denominator = std::sqrt(leftPower * rightPower);
        const double score = denominator > 1.0e-12 ? correlation / denominator : 0.0;
        candidates[count++] = {score, candidateBpm};
    }
    if (count == 0u) return;

    std::sort(candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>(count),
        [](const TempoCandidate& left, const TempoCandidate& right) {
            return left.score > right.score;
        });
    const double bestScore = candidates[0].score;
    const TempoCandidate* selected = &candidates[0];
    for (std::size_t i = 1u; i < count; ++i) {
        if (candidates[i].score < bestScore * 0.985) break;
        if (candidates[i].bpm > selected->bpm) selected = &candidates[i];
    }

    double secondScore = 0.0;
    for (std::size_t i = 0u; i < count; ++i) {
        if (std::abs(candidates[i].bpm - selected->bpm) >= 6) {
            secondScore = candidates[i].score;
            break;
        }
    }
    bpm = selected->bpm;
    confidence = std::clamp(
        std::max(0.0, selected->score - secondScore) +
        std::max(0.0, selected->score - 0.18) * 0.35, 0.0, 1.0);
}

void estimateSwing(const AudioBuffer& audio, int bpm,
                   int& swingPercent, double& confidence) {
    if (bpm < 60 || bpm > 190) return;
    const std::size_t hop = std::max<std::size_t>(
        1u, static_cast<std::size_t>(audio.sampleRate / 100));
    const std::size_t windows = (audio.frames() + hop - 1u) / hop;
    const double beatWindows = static_cast<double>(audio.sampleRate) * 60.0 /
        (static_cast<double>(bpm) * static_cast<double>(hop));
    if (windows < 100u || beatWindows < 8.0) return;

    std::vector<double> flux(windows, 0.0);
    double previousRms = 0.0;
    double maximum = 0.0;
    for (std::size_t window = 0; window < windows; ++window) {
        const std::size_t first = window * hop;
        const std::size_t last = std::min(audio.frames(), first + hop);
        double energy = 0.0;
        for (std::size_t frame = first; frame < last; ++frame) {
            double mono = audio.samples[frame * static_cast<std::size_t>(audio.channels)];
            if (audio.channels == 2)
                mono = 0.5 * (mono + audio.samples[frame * 2u + 1u]);
            energy += mono * mono;
        }
        const double rms = std::sqrt(energy / static_cast<double>(last - first));
        flux[window] = std::max(0.0, rms - previousRms);
        previousRms = rms;
        maximum = std::max(maximum, flux[window]);
    }
    if (maximum <= 1.0e-9) return;

    std::vector<double> offbeatRatios;
    const auto beatCount = static_cast<std::size_t>(
        static_cast<double>(windows) / beatWindows);
    offbeatRatios.reserve(beatCount);
    for (std::size_t beat = 0; beat < beatCount; ++beat) {
        const auto beatStart = static_cast<std::size_t>(
            std::llround(static_cast<double>(beat) * beatWindows));
        const auto searchStart = beatStart + static_cast<std::size_t>(
            std::floor(beatWindows * 0.34));
        const auto searchEnd = std::min(windows, beatStart + static_cast<std::size_t>(
            std::ceil(beatWindows * 0.76)));
        if (searchStart >= searchEnd) continue;

        std::size_t peakWindow = searchStart;
        double peak = 0.0;
        for (std::size_t window = searchStart; window < searchEnd; ++window) {
            if (flux[window] > peak) {
                peak = flux[window];
                peakWindow = window;
            }
        }
        if (peak < maximum * 0.055) continue;
        const double phase = static_cast<double>(peakWindow - beatStart) /
            beatWindows;
        if (phase >= 0.40 && phase <= 0.72)
            offbeatRatios.push_back(phase * 100.0);
    }

    if (offbeatRatios.size() < 3u) return;
    std::sort(offbeatRatios.begin(), offbeatRatios.end());
    const std::size_t middle = offbeatRatios.size() / 2u;
    const double median = offbeatRatios.size() % 2u == 0u
        ? 0.5 * (offbeatRatios[middle - 1u] + offbeatRatios[middle])
        : offbeatRatios[middle];
    swingPercent = std::clamp(static_cast<int>(std::lround(median)), 50, 68);
    const double coverage = static_cast<double>(offbeatRatios.size()) /
        static_cast<double>(std::max<std::size_t>(1u, beatCount));
    confidence = std::clamp(coverage, 0.0, 1.0);
}

double stereoCorrelation(const AudioBuffer& audio) {
    if (audio.channels != 2) return 0.0;
    double leftSum = 0.0, rightSum = 0.0;
    double leftPower = 0.0, rightPower = 0.0, cross = 0.0;
    const std::size_t stride = std::max<std::size_t>(1u, audio.frames() / 200000u);
    for (std::size_t frame = 0; frame < audio.frames(); frame += stride) {
        const double left = audio.samples[frame * 2u];
        const double right = audio.samples[frame * 2u + 1u];
        leftSum += left;
        rightSum += right;
        leftPower += left * left;
        rightPower += right * right;
        cross += left * right;
    }
    const double count = static_cast<double>((audio.frames() + stride - 1u) / stride);
    const double covariance = cross - leftSum * rightSum / count;
    const double variance = std::sqrt(
        std::max(0.0, leftPower - leftSum * leftSum / count) *
        std::max(0.0, rightPower - rightSum * rightSum / count));
    return variance > 1.0e-12 ? std::clamp(covariance / variance, -1.0, 1.0) : 0.0;
}

} // namespace

bool analyzeReference(const AudioBuffer& audio, ReferenceAnalysis& result,
                      std::string& error) {
    result = {};
    error.clear();
    if ((audio.channels != 1 && audio.channels != 2) ||
        audio.sampleRate < 8000 || audio.sampleRate > 192000 ||
        audio.samples.empty() ||
        audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u ||
        audio.frames() > VENTU_AUDIO_MAX_FRAMES) {
        error = "Reference audio must be a finite mono/stereo buffer within the native analysis limit.";
        return false;
    }

    ventu_audio_buffer nativeAudio{
        const_cast<float*>(audio.samples.data()),
        audio.frames(),
        static_cast<unsigned>(audio.sampleRate),
        static_cast<unsigned>(audio.channels)
    };
    ventu_audio_reference_stats nativeStats{};
    if (ventu_audio_analyze_reference(&nativeAudio, &nativeStats) != 0) {
        error = "The C11 reference analyser rejected the audio buffer.";
        return false;
    }

    result.sampleRate = audio.sampleRate;
    result.analyzedFrames = audio.frames();
    result.lowBandRatio = nativeStats.low_band_ratio;
    result.midBandRatio = nativeStats.mid_band_ratio;
    result.highBandRatio = nativeStats.high_band_ratio;
    result.transientsPerSecond = nativeStats.transients_per_second;
    result.stereoCorrelation = stereoCorrelation(audio);

    estimateTempo(audio, result.estimatedBpm, result.tempoConfidence);
    estimateSwing(audio, result.estimatedBpm, result.recommendedSwingPercent,
                  result.grooveConfidence);
    estimateKey(audio, result.rootNote, result.scale, result.keyConfidence);

    result.recommendedDensityPercent = std::clamp(
        static_cast<int>(std::lround(18.0 + result.transientsPerSecond * 7.0)), 18, 92);
    result.recommendedGritPercent = std::clamp(
        static_cast<int>(std::lround(8.0 + result.highBandRatio * 72.0)), 8, 74);
    result.recommendedSaturationPercent = std::clamp(
        static_cast<int>(std::lround(10.0 + result.highBandRatio * 54.0)), 10, 68);
    const double stereoWidth = audio.channels == 2
        ? 1.0 - std::abs(result.stereoCorrelation) : 0.0;
    result.recommendedStereoPercent = std::clamp(
        static_cast<int>(std::lround(38.0 + stereoWidth * 54.0)), 38, 92);
    return true;
}

bool analyzeReferenceFile(const std::filesystem::path& path,
                          ReferenceAnalysis& result, std::string& error) {
    const AudioBuffer audio = loadWave(path, error);
    if (audio.samples.empty()) return false;
    return analyzeReference(audio, result, error);
}

void applyReference(const ReferenceAnalysis& reference, Parameters& parameters,
                    const ReferenceApplyOptions& options) {
    if (options.matchTempo && reference.tempoConfidence >= 0.12) {
        parameters.bpm = std::clamp(reference.estimatedBpm, 60, 190);
    }
    if (options.matchKey && reference.keyConfidence >= 0.035) {
        parameters.rootNote = std::clamp(reference.rootNote, 0, 11);
        parameters.scale = reference.scale;
    }
    if (options.matchGroove && reference.grooveConfidence >= 0.15) {
        parameters.swingPercent = std::clamp(reference.recommendedSwingPercent, 50, 68);
    }
    if (options.matchTexture) {
        parameters.densityPercent = reference.recommendedDensityPercent;
        parameters.gritPercent = reference.recommendedGritPercent;
        parameters.saturationPercent = reference.recommendedSaturationPercent;
        parameters.stereoPercent = reference.recommendedStereoPercent;
    }
    if (options.useReferenceAsChopSource && !parameters.sourceSamplePath.empty()) {
        parameters.sourceMixPercent = std::clamp(options.referenceMixPercent, 0, 100);
    }
}

} // namespace ventu
