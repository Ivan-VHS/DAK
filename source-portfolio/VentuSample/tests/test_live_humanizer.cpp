#include "live_humanizer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioSuiteBuffer makeSignal(std::size_t frames = 4096u) {
    ventu::AudioSuiteBuffer audio;
    audio.sampleRate = 48000;
    audio.left.resize(frames);
    audio.right.resize(frames);
    for (std::size_t i = 0; i < frames; ++i) {
        const float t = static_cast<float>(i) / 48000.0f;
        audio.left[i] = 0.52f * std::sin(2.0f * 3.14159265f * 137.0f * t)
                      + 0.16f * std::sin(2.0f * 3.14159265f * 1300.0f * t);
        audio.right[i] = 0.48f * std::sin(2.0f * 3.14159265f * 137.0f * t + 0.07f)
                       + 0.14f * std::sin(2.0f * 3.14159265f * 900.0f * t);
    }
    return audio;
}

void testRegistryAndSourceDefaults() {
    const auto& catalog = ventu::liveHumanizerCatalog();
    require(catalog.size() == 133u, "all source registry entries must exist");
    std::set<std::string_view> ids;
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        const auto& module = catalog[i];
        require(module.index == i + 1u, "module order must match source registry");
        require(!module.id.empty() && !module.name.empty(), "module metadata must be complete");
        require(ids.insert(module.id).second, "module IDs must be unique");
        require(ventu::findLiveHumanizer(module.id) == &module, "stable IDs must resolve");
        require(module.defaults.p5 == -0.5f, "source P5 defaults must remain exactly -0.5");
        require(module.defaults.p1 >= 0.0f && module.defaults.p1 <= 100.0f,
                "source P1 defaults must remain inside 0..100");
        require(module.defaults.p2 >= 0.0f && module.defaults.p2 <= 100.0f,
                "source P2 defaults must remain inside 0..100");
        require(module.defaults.p3 >= 0.0f && module.defaults.p3 <= 100.0f,
                "source P3 defaults must remain inside 0..100");
        require(module.defaults.p4 >= 0.0f && module.defaults.p4 <= 100.0f,
                "source P4 defaults must remain inside 0..100");
    }
    require(catalog.front().id == "microswing", "first module should match source");
    require(catalog.back().id == "masterhumanbus", "last module should match source");
    require(catalog[83].id == "dynamiceqlive", "non-ASCII source module should have stable ASCII ID");
}

void testEveryModuleProcessesAudio() {
    for (const auto& module : ventu::liveHumanizerCatalog()) {
        auto audio = makeSignal();
        const auto before = audio.left;
        std::string error;
        require(ventu::processLiveHumanizer(audio, module.id, module.defaults, error),
                "every registered module must dispatch to a DSP family processor");
        require(error.empty(), "successful processing must clear diagnostics");
        require(audio.valid(), "processed output must remain finite and bounded in size");
        bool changed = false;
        for (std::size_t i = 0; i < audio.frames(); ++i) {
            if (std::abs(audio.left[i] - before[i]) > 1.0e-7f) { changed = true; break; }
        }
        require(changed, "each module must alter the signal using its family variant and defaults");
    }
}

void testDeterministicChainAndAtomicFailure() {
    auto a = makeSignal(8192u);
    auto b = a;
    std::vector<ventu::LiveHumanizerChainItem> chain;
    for (const auto index : {0u, 24u, 43u, 77u, 96u, 119u, 132u}) {
        const auto& module = ventu::liveHumanizerCatalog()[index];
        chain.push_back({std::string(module.id), module.defaults});
    }
    std::string error;
    require(ventu::processLiveHumanizerChain(a, chain, error), "valid chain must process");
    require(ventu::processLiveHumanizerChain(b, chain, error), "same chain must process twice");
    require(a.left == b.left && a.right == b.right, "same audio and parameters must render identically");

    auto unchanged = makeSignal();
    const auto originalLeft = unchanged.left;
    const auto originalRight = unchanged.right;
    const std::vector<ventu::LiveHumanizerChainItem> invalid{
        {"microswing", ventu::liveHumanizerCatalog()[0].defaults},
        {"not-a-module", {}}
    };
    require(!ventu::processLiveHumanizerChain(unchanged, invalid, error),
            "unknown step must fail");
    require(unchanged.left == originalLeft && unchanged.right == originalRight,
            "a rejected chain must leave the source buffer untouched");
}

void testParameterValidationAndBypass() {
    auto audio = makeSignal();
    const auto before = audio.left;
    auto invalid = ventu::liveHumanizerCatalog()[0].defaults;
    invalid.p5 = 2.0f;
    std::string error;
    require(!ventu::processLiveHumanizer(audio, "microswing", invalid, error),
            "out-of-range P5 must be rejected");
    require(audio.left == before, "invalid parameters must not mutate audio");

    auto valid = ventu::liveHumanizerCatalog()[0].defaults;
    valid.p1 = 0.0f; valid.p2 = 0.0f; valid.p3 = 0.0f; valid.p4 = 0.0f;
    auto fresh = makeSignal();
    require(ventu::processLiveHumanizer(fresh, "microswing", valid, error),
            "boundary values should remain valid");
}
}

int main() {
    testRegistryAndSourceDefaults();
    testEveryModuleProcessesAudio();
    testDeterministicChainAndAtomicFailure();
    testParameterValidationAndBypass();
    std::cout << "VentuSample Live Humanizer 133 tests passed.\n";
    return 0;
}
