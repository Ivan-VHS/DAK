#include "sample_quality.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioBuffer tone(int sampleRate, int channels, double seconds,
                        double peak = 0.25, double frequency = 997.0) {
    ventu::AudioBuffer audio;
    audio.sampleRate = sampleRate;
    audio.channels = channels;
    const auto frames = static_cast<std::size_t>(
        std::llround(static_cast<double>(sampleRate) * seconds));
    audio.samples.resize(frames * static_cast<std::size_t>(channels));
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / static_cast<double>(sampleRate);
        const float value = static_cast<float>(
            peak * std::sin(2.0 * 3.14159265358979323846 * frequency * time));
        for (int channel = 0; channel < channels; ++channel) {
            audio.samples[frame * static_cast<std::size_t>(channels) +
                          static_cast<std::size_t>(channel)] = value;
        }
    }
    return audio;
}

void testStableReportAndReadOnlyBehavior() {
    auto audio = tone(48000, 2, 1.5, 0.25);
    const auto original = audio.samples;
    const auto report = ventu::analyzeSampleQuality(audio);
    require(report.valid, "valid stereo audio should be analyzed");
    require(report.converged && report.roundsExecuted == 3u,
            "default round budget should stop after three stable reports");
    require(report.technicalScore >= 82u, "clean tone should score as strong technical audio");
    require(report.spectrum.valid, "long enough audio should receive a spectrum report");
    require(report.spectrum.centroidHz > 700.0 && report.spectrum.centroidHz < 1300.0,
            "spectrum centroid should track the test tone");
    require(std::abs(report.stereoCorrelation - 1.0) < 1.0e-6,
            "dual-mono tone should have full positive correlation");
    require(audio.samples == original, "quality analysis must never mutate source audio");
}

void testShortOneShotDoesNotFailForMissingLufs() {
    auto audio = tone(44100, 1, 0.08, 0.35, 220.0);
    const auto report = ventu::analyzeSampleQuality(audio);
    require(report.valid, "short one-shot must be accepted");
    require(!report.integratedLufs.has_value(),
            "a sub-400 ms one-shot must not fabricate integrated LUFS");
    require(report.passed, "missing integrated LUFS alone must not fail a one-shot");
}

void testSilenceAndClippingAreReported() {
    ventu::AudioBuffer silence;
    silence.sampleRate = 48000;
    silence.channels = 2;
    silence.samples.assign(48000u * 2u, 0.0F);
    const auto silent = ventu::analyzeSampleQuality(silence);
    require(silent.valid && !silent.passed && silent.technicalScore == 0u,
            "silence must fail the signal-quality gate");
    require(!silent.issues.empty() && silent.issues.front().code == "sample.signal.silent",
            "silence must have a stable diagnostic code");

    auto clipped = tone(48000, 2, 0.5, 1.0);
    const auto clippedReport = ventu::analyzeSampleQuality(clipped);
    bool foundClipping = false;
    for (const auto& issue : clippedReport.issues) {
        if (issue.code == "sample.peak.clipping") foundClipping = true;
    }
    require(foundClipping, "near-full-scale samples must trigger the clipping diagnostic");
    require(clippedReport.technicalScore < 100u,
            "clipping must reduce the technical score");
}

void testPhaseCancellationAndInvalidInput() {
    auto antiPhase = tone(48000, 2, 1.0, 0.4);
    for (std::size_t frame = 0u; frame < antiPhase.frames(); ++frame) {
        antiPhase.samples[frame * 2u + 1u] = -antiPhase.samples[frame * 2u];
    }
    const auto antiReport = ventu::analyzeSampleQuality(antiPhase);
    bool foundPhaseWarning = false;
    for (const auto& issue : antiReport.issues) {
        if (issue.code == "sample.stereo.phase_cancellation") foundPhaseWarning = true;
    }
    require(foundPhaseWarning, "anti-phase stereo must produce a mono compatibility warning");
    require(antiReport.monoFoldDownAvailable &&
            antiReport.monoFoldDownRmsRatio < 0.01,
            "mono fold-down ratio must expose near-total cancellation");

    auto malformed = tone(48000, 2, 0.5);
    malformed.samples.pop_back();
    require(!ventu::analyzeSampleQuality(malformed).valid,
            "incomplete PCM frames must be rejected");

    auto contaminated = tone(48000, 1, 0.5);
    contaminated.samples[4] = std::numeric_limits<float>::quiet_NaN();
    require(!ventu::analyzeSampleQuality(contaminated).valid,
            "non-finite input must be rejected");
}

void testRoundBudgetAndProfileValidation() {
    ventu::SampleQualityOptions options;
    options.maxRounds = 653u;
    std::string error;
    require(!ventu::validateSampleQualitySettings({}, options, error),
            "round budgets below 654 must be rejected");

    options.maxRounds = 6548531252ull;
    require(!ventu::validateSampleQualitySettings({}, options, error),
            "round budgets above the hard configured maximum must be rejected");

    options.maxRounds = 654u;
    options.stableRounds = 1u;
    require(!ventu::validateSampleQualitySettings({}, options, error),
            "stability window must contain at least two reports");

    options.stableRounds = 3u;
    options.maxRounds = 6548531251ull;
    require(ventu::validateSampleQualitySettings({}, options, error),
            "the documented maximum round budget must be accepted");
    auto audio = tone(48000, 1, 0.75);
    const auto report = ventu::analyzeSampleQuality(audio, {}, options);
    require(report.converged && report.roundsExecuted == 3u,
            "a huge requested ceiling must still stop immediately after stable evidence");
}

void testLoudnessTargetIsProfileSpecific() {
    auto audio = tone(48000, 2, 2.0, 0.12589254117941673);
    ventu::SampleQualityProfile profile;
    profile.targetIntegratedLufs = -18.0;
    profile.loudnessToleranceDb = 0.2;
    const auto report = ventu::analyzeSampleQuality(audio, profile);
    require(report.valid && report.integratedLufs.has_value(),
            "long tone should produce integrated loudness");
    require(std::abs(*report.integratedLufs - (-18.0)) < 0.05,
            "loudness target test fixture should measure close to -18 LUFS");
    bool foundTargetIssue = false;
    for (const auto& issue : report.issues) {
        if (issue.code == "sample.loudness.out_of_target") foundTargetIssue = true;
    }
    require(!foundTargetIssue, "a matching loudness target should not trigger a warning");
}
}

int main() {
    testStableReportAndReadOnlyBehavior();
    testShortOneShotDoesNotFailForMissingLufs();
    testSilenceAndClippingAreReported();
    testPhaseCancellationAndInvalidInput();
    testRoundBudgetAndProfileValidation();
    testLoudnessTargetIsProfileSpecific();
    std::cout << "VentuSample sample quality gate tests passed.\n";
    return 0;
}
