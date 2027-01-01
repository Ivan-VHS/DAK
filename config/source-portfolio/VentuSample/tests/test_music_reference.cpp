#include "music_reference.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void addPulse(ventu::AudioBuffer& audio, std::size_t start) {
    constexpr double pi = 3.14159265358979323846;
    const std::size_t length = static_cast<std::size_t>(audio.sampleRate / 80);
    for (std::size_t index = 0u; index < length && start + index < audio.frames(); ++index) {
        const double time = static_cast<double>(index) / audio.sampleRate;
        const double envelope = std::exp(-time * 90.0);
        const float sample = static_cast<float>(
            std::sin(2.0 * pi * 920.0 * time) * envelope * 0.85);
        const std::size_t base = (start + index) * 2u;
        audio.samples[base] += sample;
        audio.samples[base + 1u] += sample;
    }
}
}

int main() {
    ventu::AudioBuffer reference;
    reference.sampleRate = 22050;
    reference.channels = 2;
    reference.samples.assign(static_cast<std::size_t>(reference.sampleRate * 8) * 2u, 0.0F);
    for (int beat = 0; beat < 16; ++beat) {
        const auto frame = static_cast<std::size_t>(beat)
            * static_cast<std::size_t>(reference.sampleRate / 2);
        addPulse(reference, frame);
    }

    const auto profile = ventu::analyzeMusicReference(reference);
    require(profile.valid, "a bounded non-empty audio reference should be analyzable");
    require(profile.estimatedBpm == 120, "regular half-second pulses should estimate 120 BPM");
    require(profile.bpmConfidence >= 0.25, "clear periodic attacks should provide useful BPM confidence");
    require(profile.transientPerSecond > 1.0, "transient density should be measured from the reference");
    require(std::isfinite(profile.rms) && profile.rms > 0.0, "reference RMS should be finite and non-zero");
    const double bandTotal = profile.lowBandPercent + profile.midBandPercent + profile.highBandPercent;
    require(std::abs(bandTotal - 100.0) < 0.01, "spectral band percentages should sum to 100");
    require(profile.stereoWidthPercent >= 0.0 && profile.stereoWidthPercent <= 100.0,
            "stereo width estimate should be bounded");

    ventu::Parameters original;
    original.bpm = 93;
    original.swingPercent = 58;
    original.densityPercent = 64;
    const auto unchanged = ventu::applyMusicReference(profile, original, 0);
    require(unchanged.bpm == original.bpm && unchanged.swingPercent == original.swingPercent
            && unchanged.densityPercent == original.densityPercent,
            "zero reference influence must leave the generation profile intact");

    auto manual = profile;
    manual.estimatedBpm = 140;
    manual.bpmConfidence = 1.0;
    manual.swingDetected = true;
    manual.estimatedSwingPercent = 62;
    manual.recommendedDensityPercent = 82;
    const auto applied = ventu::applyMusicReference(manual, original, 100);
    require(applied.bpm == 140 && applied.swingPercent == 62 && applied.densityPercent == 82,
            "full reference influence should apply measured BPM, detected swing and density");

    ventu::AudioBuffer silence;
    silence.sampleRate = 22050;
    silence.channels = 1;
    silence.samples.assign(static_cast<std::size_t>(silence.sampleRate * 2), 0.0F);
    const auto silentProfile = ventu::analyzeMusicReference(silence);
    require(silentProfile.valid && silentProfile.estimatedBpm == 0,
            "silence should remain valid audio but must not invent a tempo");

    std::cout << "VentuSample Music DNA reference tests passed.\n";
    return 0;
}
