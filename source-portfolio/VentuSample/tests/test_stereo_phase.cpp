#include "stereo_phase.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testWindowedPhaseRiskAndReadOnlyBehavior() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {
        0.25F, 0.25F, -0.25F, -0.25F,
        0.25F, -0.25F, -0.25F, 0.25F
    };
    const auto original = audio.samples;

    const auto report = ventu::analyzeStereoPhase(audio, 2u, -0.25);
    require(report.valid, "valid stereo audio must be analyzed");
    require(report.windowsAnalyzed == 2u, "each complete window must be analyzed");
    require(report.antiPhaseWindows == 1u, "anti-phase window must be counted");
    require(report.phaseRisk, "anti-phase content must surface a phase risk");
    require(std::abs(report.minCorrelation + 1.0) < 1.0e-6,
            "anti-phase window must approach -1 correlation");
    require(std::abs(report.maxCorrelation - 1.0) < 1.0e-6,
            "in-phase window must approach +1 correlation");
    require(std::abs(report.meanCorrelation) < 1.0e-6,
            "mean correlation must average measured windows");
    require(audio.samples == original, "phase analysis must not mutate audio");
}

void testSilenceAndShortTailAreSkipped() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 44100;
    audio.channels = 2;
    audio.samples = {0.0F, 0.0F, 0.0F, 0.0F, 0.25F, 0.25F};

    const auto report = ventu::analyzeStereoPhase(audio, 2u, -0.25);
    require(report.valid, "silent windows are valid input");
    require(report.windowsAnalyzed == 0u, "constant windows must not claim correlation");
    require(report.windowsSkipped == 2u, "constant windows and one-frame tails are skipped");
    require(!report.phaseRisk, "unmeasurable windows must not invent a phase risk");
}

void testInputAndParameterValidation() {
    ventu::AudioBuffer mono;
    mono.sampleRate = 44100;
    mono.channels = 1;
    mono.samples = {0.1F, -0.1F};
    require(!ventu::analyzeStereoPhase(mono).valid,
            "mono audio must not claim stereo analysis");

    ventu::AudioBuffer stereo;
    stereo.sampleRate = 48000;
    stereo.channels = 2;
    stereo.samples = {0.1F, 0.2F, -0.1F, -0.2F};
    require(!ventu::analyzeStereoPhase(stereo, 0u).valid,
            "zero-sized windows must be rejected");
    require(!ventu::analyzeStereoPhase(stereo, 2u, 0.0).valid,
            "non-negative phase threshold must be rejected");
}
} // namespace

int main() {
    testWindowedPhaseRiskAndReadOnlyBehavior();
    testSilenceAndShortTailAreSkipped();
    testInputAndParameterValidation();
    std::cout << "VentuSample stereo phase watch tests passed.\n";
    return EXIT_SUCCESS;
}
