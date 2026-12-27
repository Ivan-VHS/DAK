#include "impact_signal_bus.hpp"

#include <algorithm>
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

void testDefaultHeavyImpactIsBoundedAndCoherent() {
    const auto render = ventu::game_audio::MaxPuritySignalBus::render({});
    require(static_cast<bool>(render), "default heavy impact should render");
    require(render.channels == 2u, "impact output should be stereo");
    require(render.metrics.frames == render.interleaved.size() / 2u,
            "frame count should match the interleaved buffer");
    require(render.metrics.sample_peak > 0.1 && render.metrics.sample_peak <= 0.9,
            "sample peak should retain safe headroom");
    require(render.metrics.true_peak_estimate <= 0.94,
            "interpolated peak estimate should remain below the safety ceiling");
    require(render.metrics.rms > 0.01, "impact should contain measurable energy");
    require(render.metrics.sub_32hz_rms > 0.02,
            "heavy impact should retain a measurable 32 Hz sub component");
    require(std::abs(render.metrics.dc_offset) < 1.0e-5,
            "DC offset should be removed before publication");
    for (std::size_t i = 0; i < render.interleaved.size(); i += 2u) {
        require(render.interleaved[i] == render.interleaved[i + 1u],
                "centered mono impact should be phase-coherent in both channels");
        require(std::isfinite(render.interleaved[i]), "all output samples should be finite");
    }
}

void testRenderIsDeterministicForFixedSeed() {
    ventu::game_audio::ImpactRequest request;
    request.seed = 0x12345678u;
    request.impact_class = ventu::game_audio::ImpactClass::Special;
    const auto first = ventu::game_audio::MaxPuritySignalBus::render(request);
    const auto second = ventu::game_audio::MaxPuritySignalBus::render(request);
    require(static_cast<bool>(first) && static_cast<bool>(second),
            "both deterministic renders should succeed");
    require(first.interleaved == second.interleaved,
            "fixed seed and parameters should produce identical float PCM");

    request.seed += 1u;
    const auto different_seed = ventu::game_audio::MaxPuritySignalBus::render(request);
    require(static_cast<bool>(different_seed), "different-seed render should succeed");
    require(first.interleaved != different_seed.interleaved,
            "changing the seed should alter the deterministic transient pattern");
}

void testImpactClassesHaveDistinctProfiles() {
    ventu::game_audio::ImpactRequest request;
    request.duration_ms = 700;
    request.impact_class = ventu::game_audio::ImpactClass::Guard;
    const auto guard = ventu::game_audio::MaxPuritySignalBus::render(request);
    request.impact_class = ventu::game_audio::ImpactClass::WallSplat;
    const auto wall = ventu::game_audio::MaxPuritySignalBus::render(request);
    require(static_cast<bool>(guard) && static_cast<bool>(wall),
            "guard and wall-splat profiles should render");
    require(wall.metrics.sub_32hz_rms > guard.metrics.sub_32hz_rms,
            "wall-splat should carry more low-frequency mass than a guard contact");
    require(wall.interleaved != guard.interleaved,
            "impact classes should not collapse to the same waveform");
}

void testStrengthScalesWithoutChangingTheSignalContract() {
    ventu::game_audio::ImpactRequest request;
    request.strength_permille = 1000u;
    const auto strong = ventu::game_audio::MaxPuritySignalBus::render(request);
    request.strength_permille = 500u;
    const auto soft = ventu::game_audio::MaxPuritySignalBus::render(request);
    require(static_cast<bool>(strong) && static_cast<bool>(soft),
            "both strength variants should render");
    require(soft.metrics.sample_peak < strong.metrics.sample_peak,
            "lower strength must reduce output peak instead of being normalized away");
}

void testRejectsUnboundedRequests() {
    ventu::game_audio::ImpactRequest request;
    request.sample_rate = 1000;
    require(!ventu::game_audio::MaxPuritySignalBus::render(request),
            "unsupported sample rate should fail closed");
    request.sample_rate = 48000;
    request.duration_ms = 0;
    require(!ventu::game_audio::MaxPuritySignalBus::render(request),
            "zero-duration impact should fail closed");
    request.duration_ms = 500;
    request.strength_permille = 1001;
    require(!ventu::game_audio::MaxPuritySignalBus::render(request),
            "out-of-range strength should fail closed");
}

} // namespace

int main() {
    testDefaultHeavyImpactIsBoundedAndCoherent();
    testRenderIsDeterministicForFixedSeed();
    testImpactClassesHaveDistinctProfiles();
    testStrengthScalesWithoutChangingTheSignalContract();
    testRejectsUnboundedRequests();
    std::cout << "VentuSample impact signal bus tests passed.\n";
    return 0;
}
