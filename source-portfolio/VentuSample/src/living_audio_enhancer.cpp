#include "living_audio_enhancer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace ventu {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr std::size_t kMaximumOfflineFrames = 20u * 1000u * 1000u;
constexpr std::size_t kProcessChunkFrames = 65536u;

double onePoleCoefficient(double milliseconds, double sampleRate) noexcept {
    return std::exp(-1.0 / (milliseconds * 0.001 * sampleRate));
}

double sinc(double value) noexcept {
    if (std::abs(value) < 1.0e-12) return 1.0;
    const double angle = kPi * value;
    return std::sin(angle) / angle;
}

struct SignalMetrics {
    double peak{0.0};
    double rms{0.0};
};

SignalMetrics measure(const std::vector<float>& samples) noexcept {
    SignalMetrics result;
    double squareSum = 0.0;
    for (const float sample : samples) {
        const double value = static_cast<double>(sample);
        result.peak = std::max(result.peak, std::abs(value));
        squareSum += value * value;
    }
    if (!samples.empty()) {
        result.rms = std::sqrt(squareSum / static_cast<double>(samples.size()));
    }
    return result;
}

} // namespace

bool LivingAudioEnhancer::prepare(int sampleRate, int channels,
                                  double lookaheadMs, double releaseMs,
                                  unsigned oversampling) noexcept {
    _prepared = false;
    if (sampleRate < 8000 || sampleRate > 192000 ||
        channels < 1 || channels > static_cast<int>(kMaxChannels) ||
        !std::isfinite(lookaheadMs) || lookaheadMs < 0.0 || lookaheadMs > 20.0 ||
        !std::isfinite(releaseMs) || releaseMs < 1.0 || releaseMs > 1000.0 ||
        (oversampling != 2u && oversampling != 4u)) {
        return false;
    }

    const auto delayFrames = static_cast<std::size_t>(
        std::ceil(lookaheadMs * 0.001 * static_cast<double>(sampleRate)));
    const std::size_t taps = static_cast<std::size_t>(oversampling) * 6u + 1u;
    const std::size_t delayCapacity = delayFrames + 1u;
    const std::size_t peakCapacity = delayFrames + 2u;

    try {
        std::vector<double> coefficients(taps, 0.0);
        std::vector<double> history(taps * static_cast<std::size_t>(channels), 0.0);
        std::vector<float> delay(delayCapacity * static_cast<std::size_t>(channels), 0.0F);
        std::vector<double> peakValues(peakCapacity, 0.0);
        std::vector<std::uint64_t> peakIndices(peakCapacity, 0u);

        const auto center = static_cast<std::ptrdiff_t>(taps / 2u);
        const double cutoff = 0.45 / static_cast<double>(oversampling);
        double coefficientSum = 0.0;
        for (std::size_t tap = 0; tap < taps; ++tap) {
            const auto offset = static_cast<std::ptrdiff_t>(tap) - center;
            const double distance = static_cast<double>(offset);
            const double windowPosition = distance / static_cast<double>(center);
            const double window = 0.42 + 0.5 * std::cos(kPi * windowPosition)
                                       + 0.08 * std::cos(2.0 * kPi * windowPosition);
            const double coefficient = 2.0 * cutoff
                * sinc(2.0 * cutoff * distance) * window;
            coefficients[tap] = coefficient;
            coefficientSum += coefficient;
        }
        if (std::abs(coefficientSum) < 1.0e-12) return false;
        for (double& coefficient : coefficients) coefficient /= coefficientSum;

        _firCoefficients.swap(coefficients);
        _firHistory.swap(history);
        _delayRing.swap(delay);
        _peakValues.swap(peakValues);
        _peakIndices.swap(peakIndices);
    } catch (...) {
        return false;
    }

    _sampleRate = sampleRate;
    _channels = channels;
    _oversampling = oversampling;
    _lookaheadFrames = delayFrames;
    _latencyFrames = delayFrames + taps / (2u * static_cast<std::size_t>(oversampling));
    _firTaps = taps;
    _delayCapacity = delayCapacity;
    _peakCapacity = peakCapacity;

    const double rate = static_cast<double>(sampleRate);
    _dcCoefficient = std::exp(-2.0 * kPi * 20.0 / rate);
    _sideLowPassCoefficient = 1.0 - std::exp(-2.0 * kPi * 150.0 / rate);
    _fastAttack = 1.0 - onePoleCoefficient(3.0, rate);
    _fastRelease = 1.0 - onePoleCoefficient(24.0, rate);
    _slowAttack = 1.0 - onePoleCoefficient(45.0, rate);
    _slowRelease = 1.0 - onePoleCoefficient(150.0, rate);
    _harshAttack = 1.0 - onePoleCoefficient(8.0, rate);
    _harshRelease = 1.0 - onePoleCoefficient(100.0, rate);
    _limiterRelease = onePoleCoefficient(releaseMs, rate);
    _parameterSmoothing = onePoleCoefficient(10.0, rate);

    const double centerHz = std::min(3500.0, rate * 0.35);
    const double q = 2.35;
    const double omega = 2.0 * kPi * centerHz / rate;
    const double cosine = std::cos(omega);
    const double alpha = std::sin(omega) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    _bandB0 = alpha / a0;
    _bandB1 = 0.0;
    _bandB2 = -alpha / a0;
    _bandA1 = (-2.0 * cosine) / a0;
    _bandA2 = (1.0 - alpha) / a0;

    reset();
    _prepared = true;
    return true;
}

void LivingAudioEnhancer::reset(std::uint32_t seed) noexcept {
    std::fill(_firHistory.begin(), _firHistory.end(), 0.0);
    std::fill(_delayRing.begin(), _delayRing.end(), 0.0F);
    std::fill(_peakValues.begin(), _peakValues.end(), 0.0);
    std::fill(_peakIndices.begin(), _peakIndices.end(), 0u);
    _previousInput.fill(0.0);
    _dcPreviousInput.fill(0.0);
    _dcPreviousOutput.fill(0.0);
    _drift.fill(0.0);
    _harshZ1.fill(0.0);
    _harshZ2.fill(0.0);
    _harshEnvelope.fill(0.0);
    _firCursor = 0u;
    _peakHead = 0u;
    _peakTail = 0u;
    _peakCount = 0u;
    _frameCounter = 0u;
    _fastEnvelope = 0.0;
    _slowEnvelope = 0.0;
    _sideLow = 0.0;
    _limiterGain = 1.0;
    _currentWarmth = 0.0;
    _currentPunch = 0.0;
    _currentWidth = 0.0;
    _currentDeHarsh = 0.0;
    _currentNoise = 0.0;
    _rngState = seed == 0u ? 0x9E3779B9u : seed;
}

std::size_t LivingAudioEnhancer::latencyFrames() const noexcept {
    return _latencyFrames;
}

float LivingAudioEnhancer::nextNoise() noexcept {
    std::uint32_t value = _rngState;
    value ^= value << 13u;
    value ^= value >> 17u;
    value ^= value << 5u;
    _rngState = value;
    return static_cast<float>(static_cast<double>(value) * (1.0 / 2147483648.0) - 1.0);
}

double LivingAudioEnhancer::filterHighRateSample(std::size_t channel,
                                                  double input) noexcept {
    const std::size_t base = channel * _firTaps;
    _firHistory[base + _firCursor] = input;

    double output = 0.0;
    for (std::size_t tap = 0; tap < _firTaps; ++tap) {
        const std::size_t historyIndex = (_firCursor + _firTaps - tap) % _firTaps;
        output += _firHistory[base + historyIndex] * _firCoefficients[tap];
    }
    return output;
}

bool LivingAudioEnhancer::validOptions(const LivingAudioOptions& options) const noexcept {
    return std::isfinite(options.warmth) && options.warmth >= 0.0F && options.warmth <= 1.0F &&
           std::isfinite(options.transientPunch) && options.transientPunch >= 0.0F && options.transientPunch <= 1.0F &&
           std::isfinite(options.stereoWidth) && options.stereoWidth >= 0.0F && options.stereoWidth <= 1.0F &&
           std::isfinite(options.deHarsh) && options.deHarsh >= 0.0F && options.deHarsh <= 1.0F &&
           std::isfinite(options.noiseAmount) && options.noiseAmount >= 0.0F && options.noiseAmount <= 0.001F &&
           std::isfinite(options.outputCeiling) && options.outputCeiling >= 0.1F && options.outputCeiling <= 0.999F;
}

bool LivingAudioEnhancer::processBlock(const float* input, float* output,
                                       std::size_t frames,
                                       const LivingAudioOptions& options) noexcept {
    if (!_prepared || input == nullptr || output == nullptr ||
        frames > kMaxBlockFrames || !validOptions(options) ||
        frames > (std::numeric_limits<std::uint64_t>::max() - _frameCounter)) {
        return false;
    }

    const std::size_t sampleCount = frames * static_cast<std::size_t>(_channels);
    for (std::size_t sample = 0; sample < sampleCount; ++sample) {
        if (!std::isfinite(input[sample])) return false;
    }

    if (!options.enabled) {
        if (input != output) std::copy_n(input, sampleCount, output);
        return true;
    }

    const double warmthTarget = static_cast<double>(options.warmth);
    const double punchTarget = static_cast<double>(options.transientPunch);
    const double widthTarget = static_cast<double>(options.stereoWidth);
    const double deHarshTarget = static_cast<double>(options.deHarsh);
    const double noiseTarget = static_cast<double>(options.noiseAmount);
    const double smoothingStep = 1.0 - _parameterSmoothing;
    const double ceiling = static_cast<double>(options.outputCeiling);

    for (std::size_t frame = 0; frame < frames; ++frame, ++_frameCounter) {
        _currentWarmth += (warmthTarget - _currentWarmth) * smoothingStep;
        _currentPunch += (punchTarget - _currentPunch) * smoothingStep;
        _currentWidth += (widthTarget - _currentWidth) * smoothingStep;
        _currentDeHarsh += (deHarshTarget - _currentDeHarsh) * smoothingStep;
        _currentNoise += (noiseTarget - _currentNoise) * smoothingStep;

        std::array<double, kMaxChannels> dry{};
        std::array<double, kMaxChannels> shaped{};
        for (int channel = 0; channel < _channels; ++channel) {
            const auto index = static_cast<std::size_t>(channel);
            dry[index] = static_cast<double>(input[frame * static_cast<std::size_t>(_channels) + index]);
            _drift[index] = 0.9995 * _drift[index] + static_cast<double>(nextNoise()) * 0.00002;
        }

        const double drive = 1.0 + _currentWarmth * 1.8;
        for (unsigned phase = 0; phase < _oversampling; ++phase) {
            const double fraction = static_cast<double>(phase + 1u) / static_cast<double>(_oversampling);
            for (int channel = 0; channel < _channels; ++channel) {
                const auto index = static_cast<std::size_t>(channel);
                const double interpolated = _previousInput[index]
                    + (dry[index] - _previousInput[index]) * fraction;
                const double bias = _currentWarmth * (0.055 + _drift[index]);
                const double biasTanh = std::tanh(drive * bias);
                const double denominator = std::max(0.05, drive * (1.0 - biasTanh * biasTanh));
                const double saturated = (std::tanh(drive * (interpolated + bias)) - biasTanh)
                    / denominator;
                const double antialiased = filterHighRateSample(
                    index, interpolated + _currentWarmth * (saturated - interpolated));
                shaped[index] = antialiased;
            }
            _firCursor = (_firCursor + 1u) % _firTaps;
        }
        for (int channel = 0; channel < _channels; ++channel)
            _previousInput[static_cast<std::size_t>(channel)] = dry[static_cast<std::size_t>(channel)];

        for (int channel = 0; channel < _channels; ++channel) {
            const auto index = static_cast<std::size_t>(channel);
            const double dcBlocked = shaped[index] - _dcPreviousInput[index]
                + _dcCoefficient * _dcPreviousOutput[index];
            _dcPreviousInput[index] = shaped[index];
            _dcPreviousOutput[index] = dcBlocked;
            shaped[index] = dcBlocked;
        }

        const double detectorPeak = [&]() noexcept {
            double peak = 0.0;
            for (int channel = 0; channel < _channels; ++channel)
                peak = std::max(peak, std::abs(shaped[static_cast<std::size_t>(channel)]));
            return peak;
        }();
        const double fastCoefficient = detectorPeak > _fastEnvelope ? _fastAttack : _fastRelease;
        const double slowCoefficient = detectorPeak > _slowEnvelope ? _slowAttack : _slowRelease;
        _fastEnvelope += fastCoefficient * (detectorPeak - _fastEnvelope);
        _slowEnvelope += slowCoefficient * (detectorPeak - _slowEnvelope);
        const double attackDifference = std::max(0.0, _fastEnvelope - _slowEnvelope);
        const double punchGain = 1.0 + _currentPunch * 2.5 * std::min(attackDifference, 0.5);
        for (int channel = 0; channel < _channels; ++channel)
            shaped[static_cast<std::size_t>(channel)] *= punchGain;

        for (int channel = 0; channel < _channels; ++channel) {
            const auto index = static_cast<std::size_t>(channel);
            const double band = _bandB0 * shaped[index] + _harshZ1[index];
            _harshZ1[index] = _bandB1 * shaped[index] - _bandA1 * band + _harshZ2[index];
            _harshZ2[index] = _bandB2 * shaped[index] - _bandA2 * band;
            const double magnitude = std::abs(band);
            const double coefficient = magnitude > _harshEnvelope[index]
                ? _harshAttack : _harshRelease;
            _harshEnvelope[index] += coefficient * (magnitude - _harshEnvelope[index]);
            if (_harshEnvelope[index] > 0.12 && _currentDeHarsh > 0.0) {
                const double cut = std::min(0.45,
                    (_harshEnvelope[index] - 0.12) * _currentDeHarsh * 2.2);
                shaped[index] -= band * cut;
            }
        }

        if (_channels == 2) {
            const double mid = 0.5 * (shaped[0] + shaped[1]);
            const double side = 0.5 * (shaped[0] - shaped[1]);
            _sideLow += _sideLowPassCoefficient * (side - _sideLow);
            const double widenedSide = (side - _sideLow) * (0.6 + _currentWidth * 0.9);
            shaped[0] = mid + widenedSide;
            shaped[1] = mid - widenedSide;
        }

        const double signalLevel = 0.5 * (std::abs(shaped[0]) +
            (_channels == 2 ? std::abs(shaped[1]) : std::abs(shaped[0])));
        const double breath = static_cast<double>(nextNoise()) * _currentNoise
            * (0.1 + signalLevel);
        shaped[0] += breath;
        if (_channels == 2) shaped[1] -= breath;

        double framePeak = 0.0;
        for (int channel = 0; channel < _channels; ++channel)
            framePeak = std::max(framePeak, std::abs(shaped[static_cast<std::size_t>(channel)]));

        const std::uint64_t firstValid = _frameCounter > _lookaheadFrames
            ? _frameCounter - static_cast<std::uint64_t>(_lookaheadFrames) : 0u;
        while (_peakCount > 0u && _peakIndices[_peakHead] < firstValid) {
            _peakHead = (_peakHead + 1u) % _peakCapacity;
            --_peakCount;
        }
        while (_peakCount > 0u) {
            const std::size_t last = (_peakTail + _peakCapacity - 1u) % _peakCapacity;
            if (_peakValues[last] > framePeak) break;
            _peakTail = last;
            --_peakCount;
        }
        _peakValues[_peakTail] = framePeak;
        _peakIndices[_peakTail] = _frameCounter;
        _peakTail = (_peakTail + 1u) % _peakCapacity;
        ++_peakCount;

        const double windowPeak = _peakValues[_peakHead];
        const double targetGain = windowPeak > ceiling ? ceiling / windowPeak : 1.0;
        if (targetGain < _limiterGain) _limiterGain = targetGain;
        else _limiterGain = targetGain + _limiterRelease * (_limiterGain - targetGain);

        const std::size_t writeFrame = static_cast<std::size_t>(
            _frameCounter % static_cast<std::uint64_t>(_delayCapacity));
        for (int channel = 0; channel < _channels; ++channel) {
            const auto index = static_cast<std::size_t>(channel);
            _delayRing[writeFrame * static_cast<std::size_t>(_channels) + index]
                = static_cast<float>(shaped[index]);
        }

        const bool ready = _frameCounter >= static_cast<std::uint64_t>(_lookaheadFrames);
        const std::size_t readFrame = ready
            ? static_cast<std::size_t>((_frameCounter - _lookaheadFrames)
                % static_cast<std::uint64_t>(_delayCapacity)) : 0u;
        for (int channel = 0; channel < _channels; ++channel) {
            const auto index = static_cast<std::size_t>(channel);
            const float delayed = ready
                ? _delayRing[readFrame * static_cast<std::size_t>(_channels) + index]
                : 0.0F;
            output[frame * static_cast<std::size_t>(_channels) + index]
                = static_cast<float>(static_cast<double>(delayed) * _limiterGain);
        }
    }
    return true;
}

LivingAudioReport enhanceAudio(AudioBuffer& audio,
                               const LivingAudioOptions& options,
                               double lookaheadMs, double releaseMs,
                               unsigned oversampling) {
    LivingAudioReport report;
    if (audio.sampleRate < 8000 || audio.sampleRate > 192000 ||
        audio.channels < 1 || audio.channels > 2 ||
        audio.samples.empty() ||
        audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u) {
        report.message = "audio must contain complete mono/stereo frames at 8000..192000 Hz";
        return report;
    }

    const std::size_t frames = audio.frames();
    if (frames > kMaximumOfflineFrames) {
        report.message = "audio exceeds the offline enhancement frame limit";
        return report;
    }
    for (const float sample : audio.samples) {
        if (!std::isfinite(sample)) {
            report.message = "audio contains a non-finite sample";
            return report;
        }
    }

    const auto inputMetrics = measure(audio.samples);
    report.frames = frames;
    report.inputSamplePeak = inputMetrics.peak;
    report.inputRms = inputMetrics.rms;

    if (!options.enabled) {
        report.valid = true;
        report.outputSamplePeak = inputMetrics.peak;
        report.outputRms = inputMetrics.rms;
        report.message = "enhancement bypassed";
        return report;
    }

    LivingAudioEnhancer processor;
    if (!processor.prepare(audio.sampleRate, audio.channels,
                           lookaheadMs, releaseMs, oversampling)) {
        report.message = "invalid sample rate, channel count or enhancer timing configuration";
        return report;
    }
    processor.reset(options.seed);
    report.latencyFrames = processor.latencyFrames();
    if (frames > kMaximumOfflineFrames - report.latencyFrames) {
        report.message = "enhancer latency would exceed the offline frame limit";
        return report;
    }

    const std::size_t totalFrames = frames + report.latencyFrames;
    const std::size_t channels = static_cast<std::size_t>(audio.channels);
    const std::size_t totalSamples = totalFrames * channels;
    std::vector<float> paddedInput(totalSamples, 0.0F);
    std::vector<float> paddedOutput(totalSamples, 0.0F);
    std::copy(audio.samples.begin(), audio.samples.end(), paddedInput.begin());

    std::size_t offset = 0u;
    while (offset < totalFrames) {
        const std::size_t blockFrames = std::min(kProcessChunkFrames, totalFrames - offset);
        const std::size_t sampleOffset = offset * channels;
        if (!processor.processBlock(paddedInput.data() + sampleOffset,
                                    paddedOutput.data() + sampleOffset,
                                    blockFrames, options)) {
            report.message = "enhancer rejected a block; source audio was left unchanged";
            return report;
        }
        offset += blockFrames;
    }

    std::vector<float> processed(audio.samples.size(), 0.0F);
    const std::size_t latencySamples = report.latencyFrames * channels;
    std::copy_n(paddedOutput.begin() + static_cast<std::ptrdiff_t>(latencySamples),
                processed.size(), processed.begin());
    const auto outputMetrics = measure(processed);

    audio.samples = std::move(processed);
    report.outputSamplePeak = outputMetrics.peak;
    report.outputRms = outputMetrics.rms;
    report.valid = true;
    report.processed = true;
    report.message = "ok";
    return report;
}

} // namespace ventu
