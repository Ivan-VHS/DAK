#pragma once

#include "generator.hpp"
#include "audio_diagnostics.hpp"
#include "audio_loudness.hpp"
#include "stereo_phase.hpp"
#include "living_audio_enhancer.hpp"
#include "live_humanizer.hpp"
#include "mastering.hpp"
#include "stochastic_routing.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

enum class AudioWorkstationEngine : unsigned char {
    Quantum,
    AudioSuite,
    LiveHumanizer
};

struct AudioWorkstationModuleDescriptor {
    std::string key;
    std::string moduleId;
    std::string name;
    std::string engineName;
    std::string category;
    std::string description;
    AudioWorkstationEngine engine{AudioWorkstationEngine::Quantum};
    std::array<double, 5> defaults{};
    std::array<double, 5> minimums{};
    std::array<double, 5> maximums{};
    std::array<std::string, 5> parameterLabels{};
    std::size_t parameterCount{4u};
};

// Stable, syntax-neutral step shared by all three processor catalogues.
// Values keep the native scale of their owning engine; no implicit unit
// conversion is applied when dispatching a step.
struct AudioWorkstationStep {
    AudioWorkstationEngine engine{AudioWorkstationEngine::Quantum};
    std::string moduleId;
    std::array<double, 5> parameters{};
};

struct AudioWorkstationOptions {
    bool enableStochasticRouter{false};
    StochasticConfig stochastic;
    std::size_t stochasticPlanIndex{0u};

    bool enableLivingEnhancer{false};
    LivingAudioOptions living;

    bool enableMastering{false};
    MasteringOptions mastering;
};

struct AudioWorkstationReport {
    bool success{false};
    std::string message;
    std::string failedStage;
    std::size_t completedSteps{0u};
    std::size_t stochasticPlanCount{0u};
    std::vector<std::string> processedModules;
    AudioStats before;
    AudioStats after;
    LivingAudioReport living;
    MasteringReport mastering;
    AudioDiagnostics diagnostics;
    LoudnessAnalysis loudness;
    StereoPhaseReport stereoPhase;
};

// Union view: 133 Quantum + 66 Audio Suite + 133 Live Humanizer entries.
const std::vector<AudioWorkstationModuleDescriptor>& audioWorkstationCatalog();
const AudioWorkstationModuleDescriptor* findAudioWorkstationModule(
    std::string_view namespacedKey) noexcept;
AudioWorkstationStep makeAudioWorkstationStep(std::string_view namespacedKey);

// One transactional offline path for all supported Ventu audio processors.
// Order: selected rack modules -> optional stochastic route -> optional
// Living Audio Enhancer -> optional mastering. Caller data commits only when
// every requested stage succeeds.
AudioWorkstationReport processAudioWorkstationChain(
    const std::vector<AudioWorkstationStep>& chain,
    AudioBuffer& audio,
    const AudioWorkstationOptions& options = {});

} // namespace ventu
