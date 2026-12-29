#include "mastering.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <deque>
#include <utility>
#include <vector>

namespace ventu {
namespace {
constexpr std::size_t kMaxFrames = 20u * 1000u * 1000u;
constexpr std::size_t kTruePeakTaps = 12u;
constexpr std::ptrdiff_t kTruePeakLeft = 5;
constexpr double kPi = 3.14159265358979323846;
constexpr double kMinDbLinear = 1.0e-12;

struct SignalMetrics {
    double samplePeak{0.0};
    double rms{0.0};
    double dcOffset{0.0};
};

double toDb(double linear) {
    return 20.0 * std::log10(std::max(linear, kMinDbLinear));
}

double sinc(double value) {
    if (std::abs(value) < 1.0e-12) return 1.0;
    const double angle = kPi * value;
    return std::sin(angle) / angle;
}

SignalMetrics measureSignal(const std::vector<float>& samples,
                            std::size_t frames,
                            std::size_t channels) {
    SignalMetrics metrics;
    std::vector<double> channelSums(channels, 0.0);
    double squareSum = 0.0;
    for (std::size_t frame = 0; frame < frames; ++frame) {
        for (std::size_t channel = 0; channel < channels; ++channel) {
            const double sample = static_cast<double>(samples[frame * channels + channel]);
            metrics.samplePeak = std::max(metrics.samplePeak, std::abs(sample));
            squareSum += sample * sample;
            channelSums[channel] += sample;
        }
    }

    const double sampleCount = static_cast<double>(frames * channels);
    metrics.rms = std::sqrt(squareSum / sampleCount);
    for (double sum : channelSums) {
        metrics.dcOffset = std::max(metrics.dcOffset, std::abs(sum / static_cast<double>(frames)));
    }
    return metrics;
}

using PhaseTable = std::array<std::array<double, kTruePeakTaps>, 8>;

PhaseTable makePhaseTable(unsigned oversampling) {
    PhaseTable phases{};
    for (unsigned phase = 1; phase < oversampling; ++phase) {
        const double fraction = static_cast<double>(phase) / static_cast<double>(oversampling);
        double coefficientSum = 0.0;
        for (std::size_t tap = 0; tap < kTruePeakTaps; ++tap) {
            const double offset = static_cast<double>(static_cast<std::ptrdiff_t>(tap) - kTruePeakLeft);
            const double distance = offset - fraction;
            double window = 0.0;
            if (std::abs(distance) <= 6.0) {
                window = 0.42 + 0.5 * std::cos(kPi * distance / 6.0)
                       + 0.08 * std::cos(2.0 * kPi * distance / 6.0);
            }
            const double coefficient = sinc(distance) * window;
            phases[phase][tap] = coefficient;
            coefficientSum += coefficient;
        }
        if (std::abs(coefficientSum) > 1.0e-12) {
            for (double& coefficient : phases[phase]) coefficient /= coefficientSum;
        }
    }
    return phases;
}

double measureTruePeak(const std::vector<float>& samples,
                       std::size_t frames,
                       std::size_t channels,
                       unsigned oversampling) {
    const auto phases = makePhaseTable(oversampling);
    double peak = 0.0;

    for (std::size_t frame = 0; frame < frames; ++frame) {
        for (std::size_t channel = 0; channel < channels; ++channel) {
            peak = std::max(peak, std::abs(static_cast<double>(samples[frame * channels + channel])));
        }

        for (unsigned phase = 1; phase < oversampling; ++phase) {
            for (std::size_t channel = 0; channel < channels; ++channel) {
                double interpolated = 0.0;
                for (std::size_t tap = 0; tap < kTruePeakTaps; ++tap) {
                    const auto offset = static_cast<std::ptrdiff_t>(tap) - kTruePeakLeft;
                    const auto sourceFrame = std::clamp<std::ptrdiff_t>(
                        static_cast<std::ptrdiff_t>(frame) + offset,
                        std::ptrdiff_t{0},
                        static_cast<std::ptrdiff_t>(frames - 1u));
                    interpolated += static_cast<double>(samples[
                        static_cast<std::size_t>(sourceFrame) * channels + channel])
                        * phases[phase][tap];
                }
                peak = std::max(peak, std::abs(interpolated));
            }
        }
    }
    return peak;
}

bool validate(const AudioBuffer& audio, const MasteringOptions& options,
              std::size_t& frames, std::string& error) {
    if (audio.sampleRate < 8000 || audio.sampleRate > 192000) {
        error = "sample rate must be between 8000 and 192000 Hz";
        return false;
    }
    if (audio.channels < 1 || audio.channels > 8) {
        error = "channel count must be between 1 and 8";
        return false;
    }
    const auto channels = static_cast<std::size_t>(audio.channels);
    if (audio.samples.empty() || audio.samples.size() % channels != 0u) {
        error = "audio buffer must contain complete, non-empty frames";
        return false;
    }
    frames = audio.samples.size() / channels;
    if (frames > kMaxFrames) {
        error = "audio buffer exceeds the mastering frame limit";
        return false;
    }
    if (options.highPassHz < 0 ||
        static_cast<double>(options.highPassHz) >= static_cast<double>(audio.sampleRate) * 0.45) {
        error = "high-pass frequency must be zero or below 0.45 times the sample rate";
        return false;
    }
    if (!std::isfinite(options.inputGainDb) || options.inputGainDb < -24.0 || options.inputGainDb > 24.0) {
        error = "input gain must be finite and between -24 and +24 dB";
        return false;
    }
    if (!std::isfinite(options.ceilingDbtp) || options.ceilingDbtp < -12.0 || options.ceilingDbtp > -0.1) {
        error = "true-peak ceiling must be between -12 and -0.1 dBTP";
        return false;
    }
    if (!std::isfinite(options.lookaheadMs) || options.lookaheadMs < 0.0 || options.lookaheadMs > 20.0) {
        error = "lookahead must be between 0 and 20 ms";
        return false;
    }
    if (!std::isfinite(options.releaseMs) || options.releaseMs < 1.0 || options.releaseMs > 1000.0) {
        error = "release must be between 1 and 1000 ms";
        return false;
    }
    if (options.oversampling != 2u && options.oversampling != 4u && options.oversampling != 8u) {
        error = "true-peak oversampling must be 2x, 4x or 8x";
        return false;
    }
    for (float sample : audio.samples) {
        if (!std::isfinite(sample)) {
            error = "audio buffer contains a non-finite sample";
            return false;
        }
    }
    return true;
}

void removeDc(std::vector<float>& samples, std::size_t frames, std::size_t channels) {
    std::vector<double> means(channels, 0.0);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        for (std::size_t channel = 0; channel < channels; ++channel)
            means[channel] += static_cast<double>(samples[frame * channels + channel]);
    }
    for (double& mean : means) mean /= static_cast<double>(frames);

    for (std::size_t frame = 0; frame < frames; ++frame) {
        for (std::size_t channel = 0; channel < channels; ++channel) {
            const auto index = frame * channels + channel;
            samples[index] = static_cast<float>(static_cast<double>(samples[index]) - means[channel]);
        }
    }
}

void applyHighPass(std::vector<float>& samples, std::size_t frames,
                   std::size_t channels, int sampleRate, int cutoffHz) {
    if (cutoffHz <= 0) return;

    constexpr double q = 0.7071067811865476;
    const double omega = 2.0 * kPi * static_cast<double>(cutoffHz) / static_cast<double>(sampleRate);
    const double cosine = std::cos(omega);
    const double alpha = std::sin(omega) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    const double b0 = ((1.0 + cosine) * 0.5) / a0;
    const double b1 = (-(1.0 + cosine)) / a0;
    const double b2 = b0;
    const double a1 = (-2.0 * cosine) / a0;
    const double a2 = (1.0 - alpha) / a0;
    std::vector<double> state1(channels, 0.0);
    std::vector<double> state2(channels, 0.0);

    for (std::size_t frame = 0; frame < frames; ++frame) {
        for (std::size_t channel = 0; channel < channels; ++channel) {
            const auto index = frame * channels + channel;
            const double input = static_cast<double>(samples[index]);
            const double output = b0 * input + state1[channel];
            state1[channel] = b1 * input - a1 * output + state2[channel];
            state2[channel] = b2 * input - a2 * output;
            samples[index] = static_cast<float>(output);
        }
    }
}

std::vector<double> makeFramePeaks(const std::vector<float>& samples,
                                   std::size_t frames,
                                   std::size_t channels,
                                   unsigned oversampling) {
    const auto phases = makePhaseTable(oversampling);
    std::vector<double> peaks(frames, 0.0);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        for (std::size_t channel = 0; channel < channels; ++channel)
            peaks[frame] = std::max(peaks[frame], std::abs(static_cast<double>(samples[frame * channels + channel])));

        for (unsigned phase = 1; phase < oversampling; ++phase) {
            for (std::size_t channel = 0; channel < channels; ++channel) {
                double interpolated = 0.0;
                for (std::size_t tap = 0; tap < kTruePeakTaps; ++tap) {
                    const auto offset = static_cast<std::ptrdiff_t>(tap) - kTruePeakLeft;
                    const auto sourceFrame = std::clamp<std::ptrdiff_t>(
                        static_cast<std::ptrdiff_t>(frame) + offset,
                        std::ptrdiff_t{0},
                        static_cast<std::ptrdiff_t>(frames - 1u));
                    interpolated += static_cast<double>(samples[
                        static_cast<std::size_t>(sourceFrame) * channels + channel])
                        * phases[phase][tap];
                }
                peaks[frame] = std::max(peaks[frame], std::abs(interpolated));
            }
        }
    }
    return peaks;
}

} // namespace

MasteringReport masterAudio(AudioBuffer& audio, const MasteringOptions& options) {
    MasteringReport report;
    std::size_t frames = 0;
    if (!validate(audio, options, frames, report.message)) return report;

    const auto channels = static_cast<std::size_t>(audio.channels);
    report.frames = frames;
    const auto inputMetrics = measureSignal(audio.samples, frames, channels);
    report.inputSamplePeak = inputMetrics.samplePeak;
    report.inputRms = inputMetrics.rms;
    report.inputDcOffset = inputMetrics.dcOffset;

    if (!options.enabled) {
        report.outputSamplePeak = inputMetrics.samplePeak;
        report.outputRms = inputMetrics.rms;
        report.outputDcOffset = inputMetrics.dcOffset;
        report.inputTruePeakDbtp = toDb(measureTruePeak(
            audio.samples, frames, channels, options.oversampling));
        report.outputTruePeakDbtp = report.inputTruePeakDbtp;
        report.valid = true;
        report.message = "mastering bypassed";
        return report;
    }

    auto processed = audio.samples;
    if (options.removeDc) removeDc(processed, frames, channels);
    applyHighPass(processed, frames, channels, audio.sampleRate, options.highPassHz);

    const double inputGain = std::pow(10.0, options.inputGainDb / 20.0);
    if (std::abs(inputGain - 1.0) > 1.0e-12) {
        for (float& sample : processed)
            sample = static_cast<float>(static_cast<double>(sample) * inputGain);
    }

    const double inputTruePeak = measureTruePeak(
        audio.samples, frames, channels, options.oversampling);
    report.inputTruePeakDbtp = toDb(inputTruePeak);

    const auto framePeaks = makeFramePeaks(
        processed, frames, channels, options.oversampling);
    const std::size_t lookaheadFrames = static_cast<std::size_t>(std::ceil(
        options.lookaheadMs * 0.001 * static_cast<double>(audio.sampleRate)));
    const double ceiling = std::pow(10.0, options.ceilingDbtp / 20.0);
    const double releaseCoefficient = std::exp(-1.0 /
        (options.releaseMs * 0.001 * static_cast<double>(audio.sampleRate)));
    std::deque<std::size_t> peakWindow;
    std::size_t nextFrame = 0;
    double gain = 1.0;
    double minimumGain = 1.0;

    for (std::size_t frame = 0; frame < frames; ++frame) {
        const std::size_t lastFrame = std::min(frames - 1u, frame + lookaheadFrames);
        while (nextFrame <= lastFrame) {
            while (!peakWindow.empty() && framePeaks[peakWindow.back()] <= framePeaks[nextFrame])
                peakWindow.pop_back();
            peakWindow.push_back(nextFrame);
            ++nextFrame;
        }
        while (!peakWindow.empty() && peakWindow.front() < frame) peakWindow.pop_front();

        const double futurePeak = framePeaks[peakWindow.front()];
        const double targetGain = futurePeak > ceiling ? ceiling / futurePeak : 1.0;
        if (targetGain < gain) {
            gain = targetGain;
        } else {
            gain = 1.0 - (1.0 - gain) * releaseCoefficient;
        }
        minimumGain = std::min(minimumGain, gain);
        for (std::size_t channel = 0; channel < channels; ++channel) {
            const auto index = frame * channels + channel;
            processed[index] = static_cast<float>(static_cast<double>(processed[index]) * gain);
        }
    }

    double outputTruePeak = measureTruePeak(
        processed, frames, channels, options.oversampling);
    double safetyGain = 1.0;
    if (outputTruePeak > ceiling) {
        safetyGain = ceiling / outputTruePeak * 0.999999;
        for (float& sample : processed)
            sample = static_cast<float>(static_cast<double>(sample) * safetyGain);
        outputTruePeak *= safetyGain;
    }

    for (float sample : processed) {
        if (!std::isfinite(sample)) {
            report.message = "mastering produced a non-finite sample";
            return report;
        }
    }

    const auto outputMetrics = measureSignal(processed, frames, channels);
    report.outputSamplePeak = outputMetrics.samplePeak;
    report.outputRms = outputMetrics.rms;
    report.outputDcOffset = outputMetrics.dcOffset;
    report.outputTruePeakDbtp = toDb(outputTruePeak);
    report.maxGainReductionDb = toDb(1.0 / std::max(minimumGain * safetyGain, kMinDbLinear));
    audio.samples = std::move(processed);
    report.valid = true;
    report.processed = true;
    report.message = "ok";
    return report;
}

} // namespace ventu
