#include "audio_workstation.hpp"

#include "audio_suite.hpp"
#include "audio_diagnostics.hpp"
#include "audio_loudness.hpp"
#include "stereo_phase.hpp"
#include "quantum_audio.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace ventu {
namespace {

constexpr std::size_t kMaximumFrames = 20u * 1000u * 1000u;
constexpr std::size_t kMaximumChainSteps = 512u;

std::string asString(std::string_view value) {
    return std::string(value.data(), value.size());
}

bool validAudioBuffer(const AudioBuffer& audio, std::string& error) {
    if (audio.channels != 1 && audio.channels != 2) {
        error = "VWA-E0001: workstation input must be mono or stereo.";
        return false;
    }
    if (audio.sampleRate < 8000 || audio.sampleRate > 192000
        || audio.samples.empty()
        || audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u) {
        error = "VWA-E0002: invalid sample rate or interleaved buffer shape.";
        return false;
    }
    if (audio.frames() == 0u || audio.frames() > kMaximumFrames) {
        error = "VWA-E0003: audio frame count is outside the 20-million-frame limit.";
        return false;
    }
    if (!std::all_of(audio.samples.begin(), audio.samples.end(),
                     [](float sample) { return std::isfinite(sample); })) {
        error = "VWA-E0004: audio buffer contains a non-finite sample.";
        return false;
    }
    return true;
}

AudioSuiteBuffer toSuiteBuffer(const AudioBuffer& audio) {
    AudioSuiteBuffer result;
    result.sampleRate = audio.sampleRate;
    result.left.resize(audio.frames());
    result.right.resize(audio.frames());
    if (audio.channels == 1) {
        result.left = audio.samples;
        result.right = audio.samples;
    } else {
        for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
            result.left[frame] = audio.samples[frame * 2u];
            result.right[frame] = audio.samples[frame * 2u + 1u];
        }
    }
    return result;
}

void copySuiteSamples(const AudioSuiteBuffer& source, AudioBuffer& destination) {
    if (destination.channels == 1) {
        destination.samples.resize(source.frames());
        for (std::size_t frame = 0; frame < source.frames(); ++frame)
            destination.samples[frame] = 0.5f * (source.left[frame] + source.right[frame]);
        return;
    }
    destination.samples.resize(source.frames() * 2u);
    for (std::size_t frame = 0; frame < source.frames(); ++frame) {
        destination.samples[frame * 2u] = source.left[frame];
        destination.samples[frame * 2u + 1u] = source.right[frame];
    }
}

AudioWorkstationModuleDescriptor makeDescriptor(
    AudioWorkstationEngine engine, std::string id, std::string name,
    std::string category, std::string description,
    std::array<double, 5> defaults,
    std::array<std::string, 5> labels,
    std::size_t parameterCount = 5u) {
    AudioWorkstationModuleDescriptor item;
    item.engine = engine;
    item.moduleId = std::move(id);
    item.name = std::move(name);
    item.category = std::move(category);
    item.description = std::move(description);
    item.parameterCount = parameterCount;
    item.defaults = defaults;
    item.parameterLabels = std::move(labels);
    item.minimums.fill(0.0);
    item.maximums.fill(1.0);
    if (engine == AudioWorkstationEngine::LiveHumanizer) {
        item.minimums = {0.0, 0.0, 0.0, 0.0, -1.0};
        item.maximums = {100.0, 100.0, 100.0, 100.0, 1.0};
        item.engineName = "Live Humanizer";
        item.key = "humanizer:" + item.moduleId;
    } else if (engine == AudioWorkstationEngine::AudioSuite) {
        item.engineName = "Audio Suite";
        item.key = "suite:" + item.moduleId;
    } else {
        item.engineName = "Quantum Audio";
        item.key = "quantum:" + item.moduleId;
    }
    return item;
}

const std::vector<AudioWorkstationModuleDescriptor>& catalogStorage() {
    static const std::vector<AudioWorkstationModuleDescriptor> catalog = [] {
        std::vector<AudioWorkstationModuleDescriptor> result;
        result.reserve(332u);

        const std::array<std::string, 5> quantumLabels{
            "Amount", "Tone", "Rate", "Mix", "Unused"
        };
        for (const auto& module : quantumAudioPlugins()) {
            result.push_back(makeDescriptor(
                AudioWorkstationEngine::Quantum, asString(module.id),
                asString(module.name), asString(quantumAudioCategoryName(module.category)),
                asString(module.description),
                {module.defaults.amount, module.defaults.tone,
                 module.defaults.rate, module.defaults.mix, 0.0},
                quantumLabels, 4u));
        }

        const std::array<std::string, 5> suiteLabels{
            "Amount", "Wet", "Rate", "Tone", "Width"
        };
        for (const auto& module : audioPluginCatalog()) {
            result.push_back(makeDescriptor(
                AudioWorkstationEngine::AudioSuite, module.id, module.name,
                module.category, module.description,
                {0.55, 0.35, 0.25, 0.55, 0.50},
                suiteLabels, 5u));
        }

        const std::array<std::string, 5> humanizerLabels{
            "P1", "P2", "P3", "P4", "P5"
        };
        for (const auto& module : liveHumanizerCatalog()) {
            result.push_back(makeDescriptor(
                AudioWorkstationEngine::LiveHumanizer, asString(module.id),
                asString(module.name), asString(liveHumanizerFamilyName(module.family)),
                asString(module.descriptionRu),
                {module.defaults.p1, module.defaults.p2, module.defaults.p3,
                 module.defaults.p4, module.defaults.p5},
                humanizerLabels, 5u));
        }
        return result;
    }();
    return catalog;
}

bool executeStep(const AudioWorkstationStep& step, AudioBuffer& audio,
                 std::string& error) {
    const std::string key =
        step.engine == AudioWorkstationEngine::Quantum ? "quantum:" :
        step.engine == AudioWorkstationEngine::AudioSuite ? "suite:" : "humanizer:";
    const auto* descriptor = findAudioWorkstationModule(key + step.moduleId);
    if (!descriptor || descriptor->engine != step.engine) {
        error = "VWA-E0010: module is unknown for the selected processor engine: "
            + step.moduleId;
        return false;
    }

    if (step.engine == AudioWorkstationEngine::Quantum) {
        QuantumAudioParameters parameters{
            step.parameters[0], step.parameters[1],
            step.parameters[2], step.parameters[3]
        };
        const auto result = processQuantumAudio(step.moduleId, audio, parameters);
        if (!result.success) {
            error = "Quantum Audio: " + result.message;
            return false;
        }
        error.clear();
        return true;
    }

    AudioSuiteBuffer adapted = toSuiteBuffer(audio);
    if (step.engine == AudioWorkstationEngine::AudioSuite) {
        const AudioPluginParameters parameters{
            static_cast<float>(step.parameters[0]),
            static_cast<float>(step.parameters[1]),
            static_cast<float>(step.parameters[2]),
            static_cast<float>(step.parameters[3]),
            static_cast<float>(step.parameters[4])
        };
        if (!processAudioPlugin(adapted, step.moduleId, parameters, error)) return false;
    } else {
        const LiveHumanizerParameters parameters{
            static_cast<float>(step.parameters[0]),
            static_cast<float>(step.parameters[1]),
            static_cast<float>(step.parameters[2]),
            static_cast<float>(step.parameters[3]),
            static_cast<float>(step.parameters[4])
        };
        if (!processLiveHumanizer(adapted, step.moduleId, parameters, error)) return false;
    }
    if (!adapted.valid()) {
        error = "VWA-E0011: adapted stereo processor returned an invalid buffer.";
        return false;
    }
    copySuiteSamples(adapted, audio);
    error.clear();
    return true;
}

} // namespace

const std::vector<AudioWorkstationModuleDescriptor>& audioWorkstationCatalog() {
    return catalogStorage();
}

const AudioWorkstationModuleDescriptor* findAudioWorkstationModule(
    std::string_view namespacedKey) noexcept {
    const auto& catalog = catalogStorage();
    const auto found = std::find_if(catalog.begin(), catalog.end(),
        [&](const auto& item) { return std::string_view(item.key) == namespacedKey; });
    return found == catalog.end() ? nullptr : &*found;
}

AudioWorkstationStep makeAudioWorkstationStep(std::string_view namespacedKey) {
    AudioWorkstationStep result;
    const auto* descriptor = findAudioWorkstationModule(namespacedKey);
    if (!descriptor) return result;
    result.engine = descriptor->engine;
    result.moduleId = descriptor->moduleId;
    result.parameters = descriptor->defaults;
    return result;
}

AudioWorkstationReport processAudioWorkstationChain(
    const std::vector<AudioWorkstationStep>& chain,
    AudioBuffer& audio,
    const AudioWorkstationOptions& options) {
    AudioWorkstationReport report;
    std::string error;
    if (!validAudioBuffer(audio, error)) {
        report.message = error;
        report.failedStage = "input-validation";
        return report;
    }
    if (chain.size() > kMaximumChainSteps) {
        report.message = "VWA-E0005: workstation chain exceeds the 512-step limit.";
        report.failedStage = "chain-validation";
        return report;
    }

    report.before = measure(audio);
    report.after = report.before;
    AudioBuffer candidate = audio;
    report.processedModules.reserve(chain.size());

    for (const auto& step : chain) {
        if (!executeStep(step, candidate, error)) {
            const std::string prefix =
                step.engine == AudioWorkstationEngine::Quantum ? "quantum:" :
                step.engine == AudioWorkstationEngine::AudioSuite ? "suite:" : "humanizer:";
            report.failedStage = prefix + step.moduleId;
            report.message = "Workstation chain stopped at '" + report.failedStage
                + "': " + error;
            return report;
        }
        const std::string prefix =
            step.engine == AudioWorkstationEngine::Quantum ? "quantum:" :
            step.engine == AudioWorkstationEngine::AudioSuite ? "suite:" : "humanizer:";
        report.processedModules.push_back(prefix + step.moduleId);
        ++report.completedSteps;
    }

    if (options.enableStochasticRouter) {
        AudioSuiteBuffer adapted = toSuiteBuffer(candidate);
        std::vector<StochasticPlan> plans;
        if (!buildStochasticPlans(options.stochastic, {}, plans, error)) {
            report.failedStage = "stochastic-router";
            report.message = "Stochastic Router plan rejected: " + error;
            return report;
        }
        report.stochasticPlanCount = plans.size();
        if (options.stochasticPlanIndex >= plans.size()) {
            report.failedStage = "stochastic-router";
            report.message = "VWA-E0012: selected stochastic plan index is outside the generated plan set.";
            return report;
        }
        if (!processStochasticPlan(adapted, plans[options.stochasticPlanIndex],
                                   options.stochastic, error)) {
            report.failedStage = "stochastic-router";
            report.message = "Stochastic Router render failed: " + error;
            return report;
        }
        copySuiteSamples(adapted, candidate);
        report.processedModules.push_back(
            "stochastic:plan-" + std::to_string(options.stochasticPlanIndex + 1u));
        ++report.completedSteps;
    }

    if (options.enableLivingEnhancer) {
        LivingAudioOptions living = options.living;
        living.enabled = true;
        report.living = enhanceAudio(candidate, living);
        if (!report.living.valid) {
            report.failedStage = "living-audio-enhancer";
            report.message = "Living Audio Enhancer failed: " + report.living.message;
            return report;
        }
        report.processedModules.push_back("post:living-audio-enhancer");
        ++report.completedSteps;
    }

    if (options.enableMastering) {
        MasteringOptions mastering = options.mastering;
        mastering.enabled = true;
        report.mastering = masterAudio(candidate, mastering);
        if (!report.mastering.valid) {
            report.failedStage = "mastering";
            report.message = "Mastering failed: " + report.mastering.message;
            return report;
        }
        report.processedModules.push_back("post:mastering");
        ++report.completedSteps;
    }

    if (!validAudioBuffer(candidate, error)) {
        report.failedStage = "output-validation";
        report.message = "Workstation output rejected: " + error;
        return report;
    }
    report.after = measure(candidate);
    report.diagnostics = analyzeAudio(candidate);
    report.loudness = analyzeIntegratedLoudness(candidate);
    report.stereoPhase = analyzeStereoPhase(candidate);
    report.success = true;
    report.message = report.completedSteps == 0u
        ? "No-op workstation render; source buffer preserved."
        : "Unified Ventu workstation render completed.";
    audio = std::move(candidate);
    return report;
}

} // namespace ventu
