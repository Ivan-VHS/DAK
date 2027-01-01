#include "audio_diagnostics.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testStereoMetricsAndReadOnlyBehavior() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {1.0F, 1.0F, 0.0F, 0.0F, -0.5F, -0.5F, -0.5F, -0.5F};
    const auto original = audio.samples;

    const auto result = ventu::analyzeAudio(audio);
    require(result.valid, "valid stereo input must be analyzed");
    require(result.frames == 4u && result.sampleCount == 8u, "frame and sample counts must be exact");
    require(result.clippedSamples == 2u, "samples at or above the threshold must be counted");
    require(std::abs(result.peak - 1.0) < 1.0e-9, "peak must be measured");
    require(std::abs(result.rms - std::sqrt(0.375)) < 1.0e-6, "RMS must be measured across channels");
    require(std::abs(result.dcOffset) < 1.0e-9, "DC offset must use the full signal");
    require(result.stereoCorrelationValid, "stereo correlation must be available for non-constant channels");
    require(std::abs(result.stereoCorrelation - 1.0) < 1.0e-6, "identical channels must correlate at +1");
    require(audio.samples == original, "analysis must not modify the input audio");
}

void testOpeningAttackWindowRms() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.assign(4800u * 2u, 0.0F);
    for (std::size_t frame = 0u; frame < 2400u; ++frame) {
        audio.samples[frame * 2u] = 0.8F;
        audio.samples[frame * 2u + 1u] = 0.8F;
    }

    const auto report = ventu::analyzeAudio(audio);
    require(report.valid, "attack-window analysis must accept a valid sample");
    require(report.attackWindowFrames == 2400u, "attack window must cover the first 50 ms");
    require(std::abs(report.attackWindowRms - 0.8) < 1.0e-6,
            "attack-window RMS must describe the opening transient");
    require(report.rms < report.attackWindowRms,
            "whole-file RMS must remain distinct from attack-window RMS");

    ventu::AudioBuffer shortSample;
    shortSample.sampleRate = 48000;
    shortSample.channels = 1;
    shortSample.samples = {0.25F, -0.25F};
    const auto shortReport = ventu::analyzeAudio(shortSample);
    require(shortReport.valid && shortReport.attackWindowFrames == 2u,
            "short samples must use their complete available frame window");
    require(std::abs(shortReport.attackWindowRms - 0.25) < 1.0e-6,
            "short-sample attack-window RMS must remain exact");
}

void testAntiphaseAndMonoInputs() {
    ventu::AudioBuffer stereo;
    stereo.sampleRate = 44100;
    stereo.channels = 2;
    stereo.samples = {0.25F, -0.25F, -0.25F, 0.25F};
    const auto anti = ventu::analyzeAudio(stereo);
    require(anti.valid && anti.stereoCorrelationValid, "anti-phase stereo must be analyzed");
    require(std::abs(anti.stereoCorrelation + 1.0) < 1.0e-6, "anti-phase channels must correlate at -1");

    ventu::AudioBuffer mono;
    mono.sampleRate = 44100;
    mono.channels = 1;
    mono.samples = {0.1F, -0.1F};
    const auto monoResult = ventu::analyzeAudio(mono);
    require(monoResult.valid, "mono input must be supported");
    require(!monoResult.stereoCorrelationValid, "mono input must not claim stereo correlation");
}

void testSilenceAndCustomThreshold() {
    ventu::AudioBuffer silence;
    silence.sampleRate = 44100;
    silence.channels = 2;
    silence.samples = std::vector<float>(128u, 0.0F);
    const auto silent = ventu::analyzeAudio(silence);
    require(silent.valid && silent.silent, "all-zero input must be identified as silence");
    require(silent.peak == 0.0 && silent.rms == 0.0, "silence metrics must remain zero");
    require(!silent.stereoCorrelationValid, "silence must not claim a meaningful stereo correlation");

    ventu::AudioBuffer nearFullScale;
    nearFullScale.sampleRate = 44100;
    nearFullScale.channels = 1;
    nearFullScale.samples = {0.98F};
    require(ventu::analyzeAudio(nearFullScale).clippedSamples == 0u,
            "default threshold must leave a 0.98 sample unclipped");
    require(ventu::analyzeAudio(nearFullScale, 0.95).clippedSamples == 1u,
            "custom clipping threshold must be honored");
}

void testInvalidInputIsRejected() {
    ventu::AudioBuffer malformed;
    malformed.sampleRate = 48000;
    malformed.channels = 2;
    malformed.samples = {0.1F};
    require(!ventu::analyzeAudio(malformed).valid, "partial frames must be rejected");

    ventu::AudioBuffer contaminated;
    contaminated.sampleRate = 48000;
    contaminated.channels = 1;
    contaminated.samples = {std::numeric_limits<float>::quiet_NaN()};
    require(!ventu::analyzeAudio(contaminated).valid, "non-finite samples must be rejected");

    ventu::AudioBuffer valid;
    valid.sampleRate = 48000;
    valid.channels = 1;
    valid.samples = {0.2F};
    require(!ventu::analyzeAudio(valid, 0.0).valid, "invalid clipping thresholds must be rejected");
}
}


void testDeliveryQualityPolicy() {
    ventu::AudioBuffer good;
    good.sampleRate = 48000;
    good.channels = 2;
    good.samples = {0.25F, 0.10F, -0.25F, -0.10F, 0.20F, 0.05F, -0.20F, -0.05F};
    const auto accepted = ventu::assessAudioQuality(good);
    require(accepted.valid && accepted.passed,
            "moderate non-silent audio must pass the default delivery policy");
    require(accepted.findings.empty(), "accepted audio must not report findings");

    ventu::AudioBuffer tooHot;
    tooHot.sampleRate = 48000;
    tooHot.channels = 1;
    tooHot.samples = {1.0F, 0.2F};
    const auto rejected = ventu::assessAudioQuality(tooHot);
    require(rejected.valid && !rejected.passed,
            "clipped full-scale samples must fail the default delivery policy");
    bool sawPeak = false;
    bool sawClipping = false;
    for (const auto& finding : rejected.findings) {
        sawPeak = sawPeak || finding.code == "peak-ceiling";
        sawClipping = sawClipping || finding.code == "clipping";
    }
    require(sawPeak && sawClipping,
            "quality findings must identify peak-ceiling and clipping independently");

    ventu::AudioBuffer dc;
    dc.sampleRate = 48000;
    dc.channels = 1;
    dc.samples = {0.10F, 0.12F, 0.11F, 0.13F};
    const auto dcReport = ventu::assessAudioQuality(dc);
    require(!dcReport.passed, "excessive DC offset must fail the delivery policy");

    ventu::AudioBuffer silence;
    silence.sampleRate = 48000;
    silence.channels = 1;
    silence.samples = {0.0F, 0.0F};
    const auto silentReport = ventu::assessAudioQuality(silence);
    require(!silentReport.passed && silentReport.findings[0].code == "silent-audio",
            "silence must be a named policy finding");

    ventu::AudioQualityPolicy invalid;
    invalid.maximumPeak = 1.5;
    require(!ventu::assessAudioQuality(good, invalid).valid,
            "out-of-range policy values must be rejected");
}

int main() {
    testStereoMetricsAndReadOnlyBehavior();
    testOpeningAttackWindowRms();
    testAntiphaseAndMonoInputs();
    testInvalidInputIsRejected();
    testSilenceAndCustomThreshold();
    testDeliveryQualityPolicy();
    std::cout << "VentuSample audio diagnostics tests passed.\n";
    return 0;
}
