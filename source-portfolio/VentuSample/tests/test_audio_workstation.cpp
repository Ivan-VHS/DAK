#include "audio_workstation.hpp"

#include "audio_suite.hpp"
#include "quantum_audio.hpp"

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

ventu::AudioBuffer makeSignal(std::size_t frames = 4096u) {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const double t = static_cast<double>(frame) / 48000.0;
        audio.samples[frame * 2u] = static_cast<float>(
            0.45 * std::sin(2.0 * 3.141592653589793 * 93.0 * t)
            + 0.13 * std::sin(2.0 * 3.141592653589793 * 1400.0 * t));
        audio.samples[frame * 2u + 1u] = static_cast<float>(
            0.43 * std::sin(2.0 * 3.141592653589793 * 93.0 * t + 0.08)
            + 0.12 * std::sin(2.0 * 3.141592653589793 * 1100.0 * t));
    }
    return audio;
}

void testUnifiedCatalog() {
    const auto& catalog = ventu::audioWorkstationCatalog();
    require(ventu::quantumAudioPlugins().size() == 133u,
            "Quantum catalogue should retain all 133 modules");
    require(ventu::audioPluginCatalog().size() == 66u,
            "Audio Suite catalogue should retain all 66 modules");
    require(ventu::liveHumanizerCatalog().size() == 133u,
            "Live Humanizer catalogue should retain all 133 modules");
    require(catalog.size() == 332u, "unified workstation must expose 332 modules");

    std::set<std::string> keys;
    for (const auto& module : catalog) {
        require(!module.key.empty(), "every module requires a namespaced key");
        require(keys.insert(module.key).second, "namespaced module keys must be unique");
        require(ventu::findAudioWorkstationModule(module.key) != nullptr,
                "every unified catalogue key must resolve");
        const auto step = ventu::makeAudioWorkstationStep(module.key);
        require(step.moduleId == module.moduleId, "factory must preserve native module ID");
        require(step.engine == module.engine, "factory must preserve engine ownership");
        require(step.parameters == module.defaults, "factory must preserve native defaults");
    }
    require(ventu::findAudioWorkstationModule("quantum:strange-quark") != nullptr,
            "Quantum namespace should resolve");
    require(ventu::findAudioWorkstationModule("suite:aetherfold") != nullptr,
            "Audio Suite namespace should resolve");
    require(ventu::findAudioWorkstationModule("humanizer:microswing") != nullptr,
            "Humanizer namespace should resolve");
}

void testMixedTransactionalChain() {
    auto audio = makeSignal();
    const auto original = audio.samples;
    std::vector<ventu::AudioWorkstationStep> chain{
        ventu::makeAudioWorkstationStep("quantum:strange-quark"),
        ventu::makeAudioWorkstationStep("suite:tape-saturator-pro"),
        ventu::makeAudioWorkstationStep("humanizer:microswing"),
        ventu::makeAudioWorkstationStep("quantum:gluon-glue")
    };
    std::string notUsed;
    chain[1].parameters = {0.68, 0.55, 0.31, 0.62, 0.50};
    chain[2].parameters = {18.0, 24.0, 16.0, 5.0, -0.5};

    const auto report = ventu::processAudioWorkstationChain(chain, audio);
    require(report.success, "mixed three-engine chain should process");
    require(report.completedSteps == 4u, "all mixed-chain steps should run");
    require(report.processedModules.size() == 4u, "report should retain full module order");
    require(report.diagnostics.valid, "unified render should include read-only audio diagnostics");
    require(report.stereoPhase.valid, "stereo material should receive a phase analysis report");
    require(audio.samples.size() == original.size(), "mixed chain must preserve sample shape");
    require(audio.samples != original, "mixed chain must change audio samples");
}

void testPostStages() {
    auto audio = makeSignal(12000u);
    ventu::AudioWorkstationOptions options;
    options.enableLivingEnhancer = true;
    options.living.noiseAmount = 0.0f;
    options.enableMastering = true;
    options.mastering.outputCeilingDbtp = -1.0;
    const auto report = ventu::processAudioWorkstationChain({}, audio, options);
    require(report.success, "Living Enhancer plus mastering should share the unified route");
    require(report.completedSteps == 2u, "both post stages must be included in the report");
    require(report.living.valid && report.mastering.valid,
            "post-stage reports should carry their native validation result");
}

void testStochasticRouterStage() {
    auto audio = makeSignal();
    ventu::AudioWorkstationOptions options;
    options.enableStochasticRouter = true;
    options.stochastic.seed = 0x12345678u;
    options.stochastic.mode = ventu::MutationMode::MicroVariation;
    options.stochastic.minPlugins = 2u;
    options.stochastic.maxPlugins = 3u;
    const auto report = ventu::processAudioWorkstationChain({}, audio, options);
    require(report.success, "stochastic stage should execute through the unified route");
    require(report.stochasticPlanCount == 1u, "micro-variation creates one plan");
    require(report.completedSteps == 1u, "stochastic plan should count as a stage");
}

void testFailureIsAtomic() {
    auto audio = makeSignal();
    const auto before = audio.samples;
    std::vector<ventu::AudioWorkstationStep> chain{
        ventu::makeAudioWorkstationStep("suite:aetherfold"),
        ventu::makeAudioWorkstationStep("humanizer:microswing")
    };
    chain[1].parameters[4] = 3.0;
    auto options = ventu::AudioWorkstationOptions{};
    options.enableLivingEnhancer = true;
    const auto report = ventu::processAudioWorkstationChain(chain, audio, options);
    require(!report.success, "invalid chain should fail");
    require(report.failedStage == "humanizer:microswing",
            "failure should identify the exact engine and module");
    require(audio.samples == before, "source signal must remain unchanged after any stage failure");
}

void testMonoBufferAdapter() {
    auto audio = makeSignal();
    audio.channels = 1;
    const std::size_t stereoFrames = audio.samples.size() / 2u;
    std::vector<float> mono;
    mono.reserve(stereoFrames);
    for (std::size_t frame = 0; frame < stereoFrames; ++frame)
        mono.push_back(audio.samples[frame * 2u]);
    audio.samples = std::move(mono);
    auto step = ventu::makeAudioWorkstationStep("suite:low-end-lock");
    const auto report = ventu::processAudioWorkstationChain({step}, audio);
    require(report.success, "mono buffers should bridge through stereo-only engines");
    require(audio.channels == 1 && audio.samples.size() == audio.frames(),
            "mono channel shape should survive the round trip");
}

} // namespace

int main() {
    testUnifiedCatalog();
    testMixedTransactionalChain();
    testPostStages();
    testStochasticRouterStage();
    testFailureIsAtomic();
    testMonoBufferAdapter();
    std::cout << "Ventu unified audio workstation tests passed (332 modules + post stages).\n";
    return 0;
}
