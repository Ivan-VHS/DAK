#include "sample_workbench.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

namespace ventu::sample_workbench {
namespace {

constexpr double kPi = std::numbers::pi_v<double>;
constexpr std::size_t kMaxSourceFrames = 20'000'000u;
constexpr int kMinBpm = 60;
constexpr int kMaxBpm = 190;

bool validBuffer(const AudioSuiteBuffer& audio, std::string& error) {
    if (!audio.valid()) {
        error = "source audio buffer is empty or has inconsistent channel lengths.";
        return false;
    }
    if (audio.sampleRate < 8000 || audio.sampleRate > 192000) {
        error = "sample rate must be within 8000..192000 Hz.";
        return false;
    }
    if (audio.frames() > kMaxSourceFrames) {
        error = "source exceeds the 20000000-frame workbench limit.";
        return false;
    }
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        if (!std::isfinite(audio.left[frame]) || !std::isfinite(audio.right[frame])) {
            error = "source contains a non-finite sample.";
            return false;
        }
    }
    return true;
}

double toDb(double value) {
    return value > 1.0e-12 ? 20.0 * std::log10(value) : -120.0;
}

std::size_t alignToZero(const AudioSuiteBuffer& audio, std::size_t position,
                        std::size_t searchFrames) {
    if (position == 0u || position >= audio.frames() || searchFrames == 0u) {
        return position;
    }
    const std::size_t begin = position > searchFrames ? position - searchFrames : 1u;
    const std::size_t end = std::min(audio.frames() - 1u, position + searchFrames);
    std::size_t best = position;
    double bestMagnitude = std::numeric_limits<double>::infinity();

    for (std::size_t frame = begin; frame <= end; ++frame) {
        const double magnitude = std::max(
            std::abs(static_cast<double>(audio.left[frame])),
            std::abs(static_cast<double>(audio.right[frame])));
        if (magnitude < bestMagnitude) {
            bestMagnitude = magnitude;
            best = frame;
        }
    }
    return best;
}

double blockRms(const AudioSuiteBuffer& audio, std::size_t begin, std::size_t end) {
    double sum = 0.0;
    for (std::size_t frame = begin; frame < end; ++frame) {
        const double mono = 0.5 * (static_cast<double>(audio.left[frame]) +
                                   static_cast<double>(audio.right[frame]));
        sum += mono * mono;
    }
    const std::size_t count = end - begin;
    return count == 0u ? 0.0 : std::sqrt(sum / static_cast<double>(count));
}

bool validateChopOptions(const ChopOptions& options, std::string& error) {
    if (options.bpm < kMinBpm || options.bpm > kMaxBpm ||
        options.bars < 1 || options.bars > 16 ||
        (options.divisionsPerBar != 4 && options.divisionsPerBar != 8 &&
         options.divisionsPerBar != 16 && options.divisionsPerBar != 32) ||
        options.maxSlices < 1 || options.maxSlices > static_cast<int>(MaxSlices) ||
        options.minSliceMs < 5 || options.minSliceMs > 500 ||
        options.microSliceMs < 30 || options.microSliceMs > 120 ||
        options.zeroCrossingSearchMs < 0 || options.zeroCrossingSearchMs > 20 ||
        !std::isfinite(options.sensitivity) || options.sensitivity < 0.0 ||
        options.sensitivity > 1.0) {
        error = "chop settings are outside their supported bounds.";
        return false;
    }
    return true;
}

void appendBoundaries(const AudioSuiteBuffer& source, const ChopOptions& options,
                      std::vector<std::size_t>& boundaries, bool& transientFallback) {
    const std::size_t frames = source.frames();
    const std::size_t maxSlices = static_cast<std::size_t>(options.maxSlices);
    boundaries.clear();
    boundaries.push_back(0u);
    transientFallback = false;

    if (options.mode == ChopMode::Grid) {
        const std::size_t count = std::min(
            maxSlices,
            static_cast<std::size_t>(options.bars * options.divisionsPerBar));
        for (std::size_t i = 1u; i < count; ++i) {
            boundaries.push_back((frames * i) / count);
        }
        boundaries.push_back(frames);
        return;
    }

    if (options.mode == ChopMode::Micro) {
        const std::size_t chunkFrames = std::max<std::size_t>(
            1u, static_cast<std::size_t>(source.sampleRate) *
                static_cast<std::size_t>(options.microSliceMs) / 1000u);
        for (std::size_t at = chunkFrames;
             at < frames && boundaries.size() < maxSlices;
             at += chunkFrames) {
            boundaries.push_back(at);
        }
        boundaries.push_back(frames);
        return;
    }

    if (options.mode == ChopMode::Asymmetric) {
        constexpr std::array<std::size_t, 8> pattern{1u, 1u, 2u, 1u, 3u, 1u, 2u, 1u};
        const std::size_t totalUnits = static_cast<std::size_t>(
            options.bars * options.divisionsPerBar);
        std::size_t unit = 0u;
        std::size_t patternIndex = 0u;
        while (unit < totalUnits && boundaries.size() < maxSlices) {
            unit = std::min(totalUnits, unit + pattern[patternIndex % pattern.size()]);
            const std::size_t boundary = (frames * unit) / totalUnits;
            if (boundary > boundaries.back()) boundaries.push_back(boundary);
            ++patternIndex;
        }
        if (boundaries.back() != frames) boundaries.push_back(frames);
        return;
    }

    const std::size_t blockFrames = std::max<std::size_t>(
        1u, static_cast<std::size_t>(source.sampleRate) / 1000u);
    const std::size_t blockCount = (frames + blockFrames - 1u) / blockFrames;
    std::vector<double> energy;
    energy.reserve(blockCount);
    double maximumEnergy = 0.0;
    for (std::size_t block = 0u; block < blockCount; ++block) {
        const std::size_t begin = block * blockFrames;
        const std::size_t end = std::min(frames, begin + blockFrames);
        const double rms = blockRms(source, begin, end);
        energy.push_back(rms);
        maximumEnergy = std::max(maximumEnergy, rms);
    }

    if (maximumEnergy <= 1.0e-9) {
        boundaries.push_back(frames);
        transientFallback = true;
        return;
    }

    const double riseThreshold = 3.0 - 1.6 * options.sensitivity;
    const double activityFloor = std::max(1.0e-9, maximumEnergy * 0.04);
    const std::size_t minGapBlocks = std::max<std::size_t>(
        1u, (static_cast<std::size_t>(source.sampleRate) *
             static_cast<std::size_t>(options.minSliceMs) / 1000u) / blockFrames);
    std::size_t lastBoundary = 0u;

    for (std::size_t block = 1u;
         block + 1u < blockCount && boundaries.size() < maxSlices;
         ++block) {
        const std::size_t baselineBegin = block > 20u ? block - 20u : 0u;
        if (baselineBegin == block) continue;
        double baselineSum = 0.0;
        for (std::size_t prior = baselineBegin; prior < block; ++prior) {
            baselineSum += energy[prior];
        }
        const double baseline = baselineSum /
            static_cast<double>(block - baselineBegin);
        const double current = energy[block];
        if (current <= activityFloor || current <= energy[block - 1u] ||
            current <= energy[block + 1u] ||
            current < baseline * riseThreshold ||
            block - lastBoundary < minGapBlocks) {
            continue;
        }

        const std::size_t onset = block * blockFrames;
        if (onset > 0u && onset < frames) {
            boundaries.push_back(onset);
            lastBoundary = block;
        }
    }
    boundaries.push_back(frames);
    if (boundaries.size() == 2u) {
        transientFallback = true;
    }
}

struct BiquadState {
    double x1{};
    double x2{};
    double y1{};
    double y2{};
};

void highPass(AudioSuiteBuffer& audio, int cutoffHz) {
    if (cutoffHz <= 0) return;
    constexpr double q = 0.7071067811865476;
    const double omega = 2.0 * kPi * static_cast<double>(cutoffHz) /
                         static_cast<double>(audio.sampleRate);
    const double cosine = std::cos(omega);
    const double alpha = std::sin(omega) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    const double b0 = ((1.0 + cosine) * 0.5) / a0;
    const double b1 = (-(1.0 + cosine)) / a0;
    const double b2 = b0;
    const double a1 = (-2.0 * cosine) / a0;
    const double a2 = (1.0 - alpha) / a0;
    BiquadState left;
    BiquadState right;

    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        const double inLeft = audio.left[frame];
        const double outLeft = b0 * inLeft + b1 * left.x1 + b2 * left.x2
                             - a1 * left.y1 - a2 * left.y2;
        left.x2 = left.x1; left.x1 = inLeft;
        left.y2 = left.y1; left.y1 = outLeft;

        const double inRight = audio.right[frame];
        const double outRight = b0 * inRight + b1 * right.x1 + b2 * right.x2
                              - a1 * right.y1 - a2 * right.y2;
        right.x2 = right.x1; right.x1 = inRight;
        right.y2 = right.y1; right.y1 = outRight;
        audio.left[frame] = static_cast<float>(outLeft);
        audio.right[frame] = static_cast<float>(outRight);
    }
}

void monoLowEnd(AudioSuiteBuffer& audio, int cutoffHz) {
    if (cutoffHz <= 0 || audio.frames() == 0u) return;
    const double coefficient = 1.0 - std::exp(
        -2.0 * kPi * static_cast<double>(cutoffHz) /
        static_cast<double>(audio.sampleRate));

    // Fold only the low-frequency side signal. Forward/backward smoothing
    // keeps the crossover's phase aligned with the original offline signal.
    std::vector<float> lowSide(audio.frames(), 0.0F);
    double state = 0.0;
    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        const double side = 0.5 *
            (static_cast<double>(audio.left[frame]) -
             static_cast<double>(audio.right[frame]));
        state += coefficient * (side - state);
        lowSide[frame] = static_cast<float>(state);
    }

    state = static_cast<double>(lowSide.back());
    for (std::size_t frame = audio.frames(); frame-- > 0u;) {
        state += coefficient * (static_cast<double>(lowSide[frame]) - state);
        lowSide[frame] = static_cast<float>(state);
    }

    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        const double left = audio.left[frame];
        const double right = audio.right[frame];
        const double center = 0.5 * (left + right);
        const double side = 0.5 * (left - right) - lowSide[frame];
        audio.left[frame] = static_cast<float>(center + side);
        audio.right[frame] = static_cast<float>(center - side);
    }
}

bool validRenderOptions(const RenderOptions& options, std::string& error) {
    if (options.bpm < kMinBpm || options.bpm > kMaxBpm ||
        options.pitchSemitones < -12 || options.pitchSemitones > 12 ||
        options.gainPercent < 0 || options.gainPercent > 100 ||
        options.headroomTargetDbfs < -18 || options.headroomTargetDbfs > 0 ||
        options.groove.sampleSwingPercent < 54 || options.groove.sampleSwingPercent > 58 ||
        options.attackMs < 0 || options.attackMs > 40 ||
        options.releaseMs < 0 || options.releaseMs > 100 ||
        options.highPassHz < 0 || options.highPassHz > 300 ||
        options.monoBelowHz < 0 || options.monoBelowHz > 300 ||
        (options.gateSubdivisionsPerBeat != 2 &&
         options.gateSubdivisionsPerBeat != 3 &&
         options.gateSubdivisionsPerBeat != 4 &&
         options.gateSubdivisionsPerBeat != 6 &&
         options.gateSubdivisionsPerBeat != 8) ||
        options.gateOpenPercent < 20 || options.gateOpenPercent > 100 ||
        options.tapeStopTailPercent < 0 || options.tapeStopTailPercent > 50 ||
        options.halfSpeedBlendPercent < 0 || options.halfSpeedBlendPercent > 35 ||
        options.halfSpeedHighPassHz < 0 || options.halfSpeedHighPassHz > 600) {
        error = "render settings are outside their supported bounds.";
        return false;
    }
    return true;
}

float interpolate(const std::vector<float>& samples, double position) {
    if (samples.empty() || position < 0.0 ||
        position > static_cast<double>(samples.size() - 1u)) {
        return 0.0F;
    }
    const std::size_t left = static_cast<std::size_t>(position);
    const std::size_t right = std::min(left + 1u, samples.size() - 1u);
    const double fraction = position - static_cast<double>(left);
    return static_cast<float>(
        static_cast<double>(samples[left]) * (1.0 - fraction) +
        static_cast<double>(samples[right]) * fraction);
}

void applyHalfSpeedLayer(AudioSuiteBuffer& audio, int blendPercent, int highPassHz) {
    if (blendPercent <= 0 || audio.frames() == 0u) return;
    const AudioSuiteBuffer dry = audio;
    AudioSuiteBuffer layer;
    layer.sampleRate = audio.sampleRate;
    layer.left.resize(audio.frames());
    layer.right.resize(audio.frames());
    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        const double sourcePosition = static_cast<double>(frame) * 0.5;
        layer.left[frame] = interpolate(dry.left, sourcePosition);
        layer.right[frame] = interpolate(dry.right, sourcePosition);
    }
    highPass(layer, highPassHz);
    const double wet = static_cast<double>(blendPercent) / 100.0;
    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        audio.left[frame] = static_cast<float>(
            static_cast<double>(dry.left[frame]) + wet * layer.left[frame]);
        audio.right[frame] = static_cast<float>(
            static_cast<double>(dry.right[frame]) + wet * layer.right[frame]);
    }
}

} // namespace

bool laneOffsetFrames(int sampleRate, int bpm, std::size_t sixteenthStep,
                      GrooveLane lane, const GrooveProfile& profile,
                      std::int64_t& offsetFrames, std::string& error) {
    offsetFrames = 0;
    error.clear();
    if (sampleRate < 8000 || sampleRate > 192000 ||
        bpm < kMinBpm || bpm > kMaxBpm ||
        profile.kickSwingPercent < 50 || profile.kickSwingPercent > 52 ||
        profile.snareSwingPercent < 50 || profile.snareSwingPercent > 58 ||
        profile.hatSwingPercent < 54 || profile.hatSwingPercent > 58 ||
        profile.percussionSwingPercent < 54 || profile.percussionSwingPercent > 58 ||
        profile.sampleSwingPercent < 54 || profile.sampleSwingPercent > 58 ||
        profile.snareOffsetMs < -12 || profile.snareOffsetMs > 12) {
        error = "groove profile is outside the supported lane swing and snare-offset bounds.";
        return false;
    }

    int swingPercent = 50;
    switch (lane) {
        case GrooveLane::Kick: swingPercent = profile.kickSwingPercent; break;
        case GrooveLane::Snare: swingPercent = profile.snareSwingPercent; break;
        case GrooveLane::Hats: swingPercent = profile.hatSwingPercent; break;
        case GrooveLane::Percussion: swingPercent = profile.percussionSwingPercent; break;
        case GrooveLane::Sample: swingPercent = profile.sampleSwingPercent; break;
    }

    const double sixteenthFrames = static_cast<double>(sampleRate) * 60.0 /
                                   (static_cast<double>(bpm) * 4.0);
    double offset = 0.0;
    if ((sixteenthStep % 2u) == 1u) {
        offset = sixteenthFrames *
                 (2.0 * static_cast<double>(swingPercent - 50) / 100.0);
    }
    if (lane == GrooveLane::Snare) {
        offset += static_cast<double>(profile.snareOffsetMs) *
                  static_cast<double>(sampleRate) / 1000.0;
    }
    offsetFrames = static_cast<std::int64_t>(std::llround(offset));
    return true;
}

const char* toString(ChopMode mode) noexcept {
    switch (mode) {
        case ChopMode::Transient: return "Transient";
        case ChopMode::Grid: return "Grid";
        case ChopMode::Micro: return "Micro";
        case ChopMode::Asymmetric: return "Asymmetric";
    }
    return "Unknown";
}

bool analyzeSample(const AudioSuiteBuffer& source, AnalysisReport& report,
                   std::string& error) {
    report = {};
    error.clear();
    if (!validBuffer(source, error)) return false;

    report.frames = source.frames();
    report.durationSeconds = static_cast<double>(source.frames()) /
                             static_cast<double>(source.sampleRate);
    const std::size_t firstFrames = std::min(
        source.frames(), static_cast<std::size_t>(source.sampleRate) * 150u / 1000u);
    double peak = 0.0;
    double sumSquares = 0.0;
    double firstSumSquares = 0.0;
    double meanLeft = 0.0;
    double meanRight = 0.0;
    double sumLeft = 0.0;
    double sumRight = 0.0;
    double covariance = 0.0;
    double low20 = 0.0;
    double low110 = 0.0;
    double low200 = 0.0;
    double low450 = 0.0;
    double lowBandSquares = 0.0;
    double midBandSquares = 0.0;
    const double c20 = 1.0 - std::exp(-2.0 * kPi * 20.0 / source.sampleRate);
    const double c110 = 1.0 - std::exp(-2.0 * kPi * 110.0 / source.sampleRate);
    const double c200 = 1.0 - std::exp(-2.0 * kPi * 200.0 / source.sampleRate);
    const double c450 = 1.0 - std::exp(-2.0 * kPi * 450.0 / source.sampleRate);

    for (std::size_t frame = 0u; frame < source.frames(); ++frame) {
        const double left = source.left[frame];
        const double right = source.right[frame];
        peak = std::max(peak, std::max(std::abs(left), std::abs(right)));
        sumSquares += 0.5 * (left * left + right * right);
        if (frame < firstFrames) {
            firstSumSquares += 0.5 * (left * left + right * right);
        }

        const double count = static_cast<double>(frame + 1u);
        const double deltaLeft = left - meanLeft;
        meanLeft += deltaLeft / count;
        const double deltaRight = right - meanRight;
        meanRight += deltaRight / count;
        sumLeft += deltaLeft * (left - meanLeft);
        sumRight += deltaRight * (right - meanRight);
        covariance += deltaLeft * (right - meanRight);

        const double mono = 0.5 * (left + right);
        low20 += c20 * (mono - low20);
        low110 += c110 * (mono - low110);
        low200 += c200 * (mono - low200);
        low450 += c450 * (mono - low450);
        const double lowBand = low110 - low20;
        const double midBand = low450 - low200;
        lowBandSquares += lowBand * lowBand;
        midBandSquares += midBand * midBand;
    }

    const double rms = std::sqrt(sumSquares / static_cast<double>(source.frames()));
    report.peakDbfs = toDb(peak);
    report.rmsDbfs = toDb(rms);
    report.crestDb = report.peakDbfs - report.rmsDbfs;
    if (firstFrames > 0u) {
        report.first150MsRmsDbfs = toDb(std::sqrt(
            firstSumSquares / static_cast<double>(firstFrames)));
    }
    report.low20To110HzDbfs = toDb(std::sqrt(
        lowBandSquares / static_cast<double>(source.frames())));
    report.mid200To450HzDbfs = toDb(std::sqrt(
        midBandSquares / static_cast<double>(source.frames())));

    const double denominator = std::sqrt(sumLeft * sumRight);
    if (denominator > 1.0e-12 && std::isfinite(denominator)) {
        report.stereoCorrelation = std::clamp(covariance / denominator, -1.0, 1.0);
        report.stereoCorrelationValid = true;
    }

    if (report.peakDbfs > -1.0) {
        report.advisories.emplace_back(
            "Source peaks are close to full scale; leave headroom before layering or saturation.");
    }
    if (report.stereoCorrelationValid && report.stereoCorrelation < 0.0) {
        report.advisories.emplace_back(
            "Stereo correlation is negative; check mono compatibility before widening or printing.");
    }
    if (report.low20To110HzDbfs > report.rmsDbfs - 8.0) {
        report.advisories.emplace_back(
            "The source carries substantial 20-110 Hz energy; keep the 32 Hz sub lane deliberate.");
    }
    if (report.mid200To450HzDbfs > report.rmsDbfs - 7.0) {
        report.advisories.emplace_back(
            "The 200-450 Hz band is prominent; audition a small subtractive cut before boosting presence.");
    }
    if (report.first150MsRmsDbfs < report.rmsDbfs - 18.0) {
        report.advisories.emplace_back(
            "The first 150 ms is much quieter than the body; inspect the attack and trim point by ear.");
    }
    if (report.advisories.empty()) {
        report.advisories.emplace_back(
            "No basic level or phase warning detected. Final sample choice still requires listening.");
    }
    return true;
}

bool buildChopMap(const AudioSuiteBuffer& source, const ChopOptions& options,
                  ChopMap& map, std::string& error) {
    map = {};
    error.clear();
    if (!validBuffer(source, error) || !validateChopOptions(options, error)) return false;

    std::vector<std::size_t> boundaries;
    appendBoundaries(source, options, boundaries, map.usedTransientFallback);
    if (boundaries.size() < 2u) {
        error = "chop map did not produce a usable boundary pair.";
        return false;
    }

    const std::size_t searchFrames = static_cast<std::size_t>(source.sampleRate) *
                                    static_cast<std::size_t>(options.zeroCrossingSearchMs) / 1000u;
    for (std::size_t i = 1u; i + 1u < boundaries.size(); ++i) {
        boundaries[i] = alignToZero(source, boundaries[i], searchFrames);
    }
    std::sort(boundaries.begin(), boundaries.end());
    boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());

    const std::size_t minimumFrames = std::max<std::size_t>(
        1u, static_cast<std::size_t>(source.sampleRate) *
            static_cast<std::size_t>(options.minSliceMs) / 1000u);
    std::vector<std::size_t> filtered;
    filtered.reserve(boundaries.size());
    filtered.push_back(0u);
    for (std::size_t i = 1u; i + 1u < boundaries.size(); ++i) {
        if (boundaries[i] - filtered.back() >= minimumFrames &&
            source.frames() - boundaries[i] >= minimumFrames) {
            filtered.push_back(boundaries[i]);
        }
    }
    filtered.push_back(source.frames());

    if (filtered.size() > MaxSlices + 1u) {
        std::vector<std::size_t> limited;
        limited.reserve(MaxSlices + 1u);
        for (std::size_t i = 0u; i <= MaxSlices; ++i) {
            const std::size_t sourceIndex =
                (i * (filtered.size() - 1u)) / MaxSlices;
            if (limited.empty() || limited.back() != filtered[sourceIndex]) {
                limited.push_back(filtered[sourceIndex]);
            }
        }
        filtered = std::move(limited);
    }

    for (std::size_t i = 0u; i + 1u < filtered.size(); ++i) {
        if (filtered[i + 1u] > filtered[i]) {
            map.slices.push_back({filtered[i], filtered[i + 1u]});
        }
    }
    if (map.slices.empty()) {
        map.slices.push_back({0u, source.frames()});
        map.usedTransientFallback = map.usedTransientFallback ||
                                    options.mode == ChopMode::Transient;
    }
    return true;
}

bool applyGatePattern(AudioSuiteBuffer& audio, int bpm,
                      int subdivisionsPerBeat, int openPercent,
                      std::string& error) {
    error.clear();
    if (!validBuffer(audio, error)) return false;
    if (bpm < kMinBpm || bpm > kMaxBpm ||
        (subdivisionsPerBeat != 2 && subdivisionsPerBeat != 3 &&
         subdivisionsPerBeat != 4 && subdivisionsPerBeat != 6 &&
         subdivisionsPerBeat != 8) ||
        openPercent < 20 || openPercent > 100) {
        error = "gate BPM, subdivision or open percentage is outside its supported range.";
        return false;
    }
    const double stepFrames = static_cast<double>(audio.sampleRate) * 60.0 /
                              static_cast<double>(bpm * subdivisionsPerBeat);
    const double openFrames = stepFrames * static_cast<double>(openPercent) / 100.0;
    const double fadeFrames = std::max(1.0, static_cast<double>(audio.sampleRate) * 0.002);

    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        const double phase = std::fmod(static_cast<double>(frame), stepFrames);
        double gain = 0.0;
        if (phase < openFrames) {
            gain = std::min(1.0, phase / fadeFrames);
            gain = std::min(gain, (openFrames - phase) / fadeFrames);
            gain = std::clamp(gain, 0.0, 1.0);
        }
        audio.left[frame] = static_cast<float>(audio.left[frame] * gain);
        audio.right[frame] = static_cast<float>(audio.right[frame] * gain);
    }
    return true;
}

bool applyTapeStop(AudioSuiteBuffer& audio, int tailPercent, std::string& error) {
    error.clear();
    if (!validBuffer(audio, error)) return false;
    if (tailPercent < 0 || tailPercent > 50) {
        error = "tape-stop tail must be within 0..50 percent.";
        return false;
    }
    if (tailPercent == 0) return true;

    const std::size_t tailFrames = std::max<std::size_t>(
        1u, audio.frames() * static_cast<std::size_t>(tailPercent) / 100u);
    const std::size_t tailStart = audio.frames() - tailFrames;
    const auto originalLeft = audio.left;
    const auto originalRight = audio.right;

    for (std::size_t offset = 0u; offset < tailFrames; ++offset) {
        const double t = static_cast<double>(offset) /
                         static_cast<double>(std::max<std::size_t>(1u, tailFrames - 1u));
        const double sourceOffset = static_cast<double>(tailFrames) *
                                    (2.0 * t - t * t);
        const double sourcePosition = static_cast<double>(tailStart) + sourceOffset;
        double envelope = 1.0;
        if (t > 0.82) {
            const double fade = std::clamp((t - 0.82) / 0.18, 0.0, 1.0);
            envelope = 1.0 - (fade * fade * (3.0 - 2.0 * fade));
        }
        const std::size_t frame = tailStart + offset;
        audio.left[frame] = static_cast<float>(
            interpolate(originalLeft, sourcePosition) * envelope);
        audio.right[frame] = static_cast<float>(
            interpolate(originalRight, sourcePosition) * envelope);
    }
    audio.left.back() = 0.0F;
    audio.right.back() = 0.0F;
    return true;
}

bool applyLowEndGuard(AudioSuiteBuffer& audio, int highPassHz,
                      int monoBelowHz, std::string& error) {
    error.clear();
    if (!validBuffer(audio, error)) return false;
    if (highPassHz < 0 || highPassHz > 300 ||
        monoBelowHz < 0 || monoBelowHz > 300 ||
        static_cast<double>(highPassHz) >= static_cast<double>(audio.sampleRate) * 0.45 ||
        static_cast<double>(monoBelowHz) >= static_cast<double>(audio.sampleRate) * 0.45) {
        error = "low-end guard frequencies must be zero or within 0..300 Hz and below Nyquist.";
        return false;
    }
    highPass(audio, highPassHz);
    monoLowEnd(audio, monoBelowHz);
    return true;
}

bool renderChopSequence(const AudioSuiteBuffer& source, const ChopMap& map,
                        const std::vector<std::size_t>& sequence,
                        const RenderOptions& options, AudioSuiteBuffer& rendered,
                        std::string& error) {
    rendered = {};
    error.clear();
    if (!validBuffer(source, error) || !validRenderOptions(options, error)) return false;
    if (map.slices.empty() || map.slices.size() > MaxSlices ||
        sequence.empty() || sequence.size() > MaxSequenceSteps) {
        error = "chop map or sequence is empty or exceeds its bounded size.";
        return false;
    }
    for (const Slice& slice : map.slices) {
        if (slice.startFrame >= slice.endFrame || slice.endFrame > source.frames()) {
            error = "chop map contains an invalid source range.";
            return false;
        }
    }
    for (const std::size_t index : sequence) {
        if (index >= map.slices.size()) {
            error = "sequence references a slice outside the chop map.";
            return false;
        }
    }

    const double framesPerQuarter = static_cast<double>(source.sampleRate) * 60.0 /
                                    static_cast<double>(options.bpm);
    const std::size_t slotFrames = static_cast<std::size_t>(
        std::max(1.0, std::round(framesPerQuarter / 4.0)));
    const std::size_t renderFrames = slotFrames * sequence.size();
    if (renderFrames == 0u || renderFrames > MaxRenderFrames) {
        error = "requested chop sequence exceeds the 8000000-frame render limit.";
        return false;
    }

    rendered.sampleRate = source.sampleRate;
    rendered.left.assign(renderFrames, 0.0F);
    rendered.right.assign(renderFrames, 0.0F);
    const double pitchRatio = std::pow(2.0, static_cast<double>(options.pitchSemitones) / 12.0);
    const double outputGain = static_cast<double>(options.gainPercent) / 100.0;
    const std::size_t attackFrames = static_cast<std::size_t>(source.sampleRate) *
                                     static_cast<std::size_t>(options.attackMs) / 1000u;
    const std::size_t releaseFrames = static_cast<std::size_t>(source.sampleRate) *
                                      static_cast<std::size_t>(options.releaseMs) / 1000u;
    std::vector<std::size_t> eventStarts(sequence.size());
    for (std::size_t i = 0u; i < sequence.size(); ++i) {
        std::int64_t offset = 0;
        if (!laneOffsetFrames(source.sampleRate, options.bpm, i,
                              GrooveLane::Sample, options.groove, offset, error)) {
            rendered = {};
            return false;
        }
        const std::int64_t start = static_cast<std::int64_t>(i * slotFrames) + offset;
        const std::int64_t boundedStart = std::clamp<std::int64_t>(
            start, 0, static_cast<std::int64_t>(renderFrames - 1u));
        eventStarts[i] = static_cast<std::size_t>(boundedStart);
    }

    for (std::size_t event = 0u; event < sequence.size(); ++event) {
        const Slice& slice = map.slices[sequence[event]];
        const std::size_t sourceLength = slice.endFrame - slice.startFrame;
        const std::size_t outputLength = static_cast<std::size_t>(
            std::ceil(static_cast<double>(sourceLength) / pitchRatio));
        const std::size_t start = eventStarts[event];
        std::size_t allowedFrames = std::min(outputLength, renderFrames - start);
        if (options.cutOnNext && event + 1u < eventStarts.size() &&
            eventStarts[event + 1u] > start) {
            allowedFrames = std::min(allowedFrames, eventStarts[event + 1u] - start);
        }
        if (allowedFrames == 0u) continue;

        for (std::size_t offset = 0u; offset < allowedFrames; ++offset) {
            const double sourceOffset = static_cast<double>(offset) * pitchRatio;
            if (sourceOffset >= static_cast<double>(sourceLength)) break;
            double envelope = 1.0;
            if (attackFrames > 0u) {
                envelope = std::min(envelope,
                    static_cast<double>(offset + 1u) /
                    static_cast<double>(attackFrames));
            }
            if (releaseFrames > 0u && allowedFrames > releaseFrames &&
                offset >= allowedFrames - releaseFrames) {
                envelope = std::min(envelope,
                    static_cast<double>(allowedFrames - offset) /
                    static_cast<double>(releaseFrames));
            }
            const std::size_t destination = start + offset;
            const double gain = outputGain * std::clamp(envelope, 0.0, 1.0);
            rendered.left[destination] += static_cast<float>(
                static_cast<double>(interpolate(
                    source.left, static_cast<double>(slice.startFrame) + sourceOffset)) * gain);
            rendered.right[destination] += static_cast<float>(
                static_cast<double>(interpolate(
                    source.right, static_cast<double>(slice.startFrame) + sourceOffset)) * gain);
        }
    }

    applyHalfSpeedLayer(rendered, options.halfSpeedBlendPercent,
                        options.halfSpeedHighPassHz);
    if (!applyLowEndGuard(rendered, options.highPassHz, options.monoBelowHz, error)) {
        rendered = {};
        return false;
    }
    if (options.gateEnabled &&
        !applyGatePattern(rendered, options.bpm, options.gateSubdivisionsPerBeat,
                          options.gateOpenPercent, error)) {
        rendered = {};
        return false;
    }
    if (options.tapeStopTailPercent > 0 &&
        !applyTapeStop(rendered, options.tapeStopTailPercent, error)) {
        rendered = {};
        return false;
    }

    if (options.headroomGuard) {
        double peak = 0.0;
        for (std::size_t frame = 0u; frame < rendered.frames(); ++frame) {
            peak = std::max(peak, std::max(
                std::abs(static_cast<double>(rendered.left[frame])),
                std::abs(static_cast<double>(rendered.right[frame]))));
        }
        const double ceiling = std::pow(
            10.0, static_cast<double>(options.headroomTargetDbfs) / 20.0);
        if (peak > ceiling && peak > 0.0) {
            const double attenuation = ceiling / peak;
            for (std::size_t frame = 0u; frame < rendered.frames(); ++frame) {
                rendered.left[frame] = static_cast<float>(
                    static_cast<double>(rendered.left[frame]) * attenuation);
                rendered.right[frame] = static_cast<float>(
                    static_cast<double>(rendered.right[frame]) * attenuation);
            }
        }
    }

    for (std::size_t frame = 0u; frame < rendered.frames(); ++frame) {
        if (!std::isfinite(rendered.left[frame]) || !std::isfinite(rendered.right[frame])) {
            rendered = {};
            error = "chop render produced a non-finite sample.";
            return false;
        }
    }
    return true;
}

} // namespace ventu::sample_workbench
