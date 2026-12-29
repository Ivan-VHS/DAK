#include "stereo_phase.hpp"

#include "audio_diagnostics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ventu {
namespace {
constexpr std::size_t kMaxWindowFrames = 1'000'000u;
constexpr double kVarianceFloor = 1.0e-24;

struct Correlation {
    bool valid{false};
    double value{0.0};
};

Correlation windowCorrelation(const AudioBuffer& audio, std::size_t begin, std::size_t end) {
    double meanLeft = 0.0;
    double meanRight = 0.0;
    double sumLeft = 0.0;
    double sumRight = 0.0;
    double covariance = 0.0;
    std::size_t count = 0u;

    for (std::size_t frame = begin; frame < end; ++frame) {
        const std::size_t offset = frame * static_cast<std::size_t>(audio.channels);
        const double left = static_cast<double>(audio.samples[offset]);
        const double right = static_cast<double>(audio.samples[offset + 1u]);
        ++count;

        const double deltaLeft = left - meanLeft;
        meanLeft += deltaLeft / static_cast<double>(count);
        const double deltaRight = right - meanRight;
        meanRight += deltaRight / static_cast<double>(count);

        sumLeft += deltaLeft * (left - meanLeft);
        sumRight += deltaRight * (right - meanRight);
        covariance += deltaLeft * (right - meanRight);
    }

    if (count < 2u || sumLeft <= kVarianceFloor || sumRight <= kVarianceFloor) {
        return {};
    }

    const double denominator = std::sqrt(sumLeft * sumRight);
    if (!std::isfinite(denominator) || denominator <= kVarianceFloor) {
        return {};
    }

    const double correlation = covariance / denominator;
    if (!std::isfinite(correlation)) return {};
    return {true, std::clamp(correlation, -1.0, 1.0)};
}
} // namespace

StereoPhaseReport analyzeStereoPhase(
    const AudioBuffer& audio,
    std::size_t windowFrames,
    double antiPhaseThreshold
) {
    StereoPhaseReport report;

    const AudioDiagnostics input = analyzeAudio(audio);
    if (!input.valid) {
        report.message = input.message;
        return report;
    }
    if (audio.channels < 2) {
        report.message = "stereo phase analysis requires at least two channels";
        return report;
    }
    if (windowFrames == 0u || windowFrames > kMaxWindowFrames) {
        report.message = "window frame count must be within 1..1000000";
        return report;
    }
    if (!std::isfinite(antiPhaseThreshold) ||
        antiPhaseThreshold < -1.0 || antiPhaseThreshold >= 0.0) {
        report.message = "anti-phase threshold must be finite and within [-1, 0)";
        return report;
    }

    report.frames = input.frames;
    double correlationSum = 0.0;
    report.minCorrelation = std::numeric_limits<double>::infinity();
    report.maxCorrelation = -std::numeric_limits<double>::infinity();

    for (std::size_t begin = 0u; begin < input.frames;) {
        const std::size_t remaining = input.frames - begin;
        const std::size_t length = std::min(windowFrames, remaining);
        const Correlation window = windowCorrelation(audio, begin, begin + length);
        if (!window.valid) {
            ++report.windowsSkipped;
        } else {
            ++report.windowsAnalyzed;
            correlationSum += window.value;
            report.minCorrelation = std::min(report.minCorrelation, window.value);
            report.maxCorrelation = std::max(report.maxCorrelation, window.value);
            if (window.value <= antiPhaseThreshold) {
                ++report.antiPhaseWindows;
            }
        }
        begin += length;
    }

    if (report.windowsAnalyzed == 0u) {
        report.minCorrelation = 0.0;
        report.maxCorrelation = 0.0;
        report.message = "no measurable stereo windows";
    } else {
        report.meanCorrelation =
            correlationSum / static_cast<double>(report.windowsAnalyzed);
        report.phaseRisk = report.antiPhaseWindows > 0u;
        report.message = "ok";
    }

    report.valid = true;
    return report;
}

} // namespace ventu
