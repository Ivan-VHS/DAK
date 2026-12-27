#pragma once

#include "audio_diagnostics.hpp"
#include "audio_loudness.hpp"
#include "mastering.hpp"
#include "quantum_audio.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

enum class SoundTarget {
    Balanced,
    HeavyweightHipHop,
    Warm,
    Wide
};

enum class SoundGap {
    LowEndStereo,
    ExcessLowEnd,
    MissingHighDetail,
    DynamicPeaks,
    WeakTransients,
    NarrowStereo,
    HarmonicWarmth,
    TruePeak
};

enum class SoundCompletionPluginKind {
    QuantumDsp,
    Mastering
};

struct SoundCompletionPlugin {
    std::string_view id;
    std::string_view name;
    SoundCompletionPluginKind kind{SoundCompletionPluginKind::QuantumDsp};
    SoundGap addresses{SoundGap::LowEndStereo};
    std::string_view purpose;
};

struct SoundCompletionProfile {
    SoundTarget target{SoundTarget::HeavyweightHipHop};
    double truePeakCeilingDbtp{-1.0};
    double maximumLowEndSideRatio{0.12};
    double maximumLowToMidDb{7.0};
    double minimumHighToMidDb{-22.0};
    double maximumCrestDb{13.5};
    double minimumCrestDb{5.5};
    std::size_t maximumPluginStages{4u};
    bool correctDcOffset{true};
    bool protectTruePeak{true};
    std::optional<double> targetIntegratedLufs;
};

struct SoundBandMetrics {
    bool valid{false};
    double lowRms{0.0};
    double midRms{0.0};
    double highRms{0.0};
    double lowToMidDb{-180.0};
    double highToMidDb{-180.0};
    double lowSideRms{0.0};
    double lowSideToMidRatio{0.0};
    double stereoSideToMidRatio{0.0};
};

struct SoundCompletionAnalysis {
    bool valid{false};
    std::string error;
    AudioDiagnostics diagnostics;
    AudioStats statistics;
    SoundBandMetrics bands;
    LoudnessAnalysis loudness;
    double truePeakDbtp{-240.0};
    bool truePeakMeasured{false};
    std::uint64_t sourceFingerprint{0u};
    std::vector<std::string> warnings;
};

struct SoundCompletionStep {
    std::string pluginId;
    QuantumAudioParameters parameters;
    SoundGap addresses{SoundGap::LowEndStereo};
    std::string reason;
};

struct SoundCompletionPlan {
    bool valid{false};
    std::string error;
    SoundTarget target{SoundTarget::HeavyweightHipHop};
    SoundCompletionProfile profile;
    std::uint64_t sourceFingerprint{0u};
    SoundCompletionAnalysis before;
    std::vector<SoundCompletionStep> plugins;
    bool masteringRequired{false};
    MasteringOptions masteringOptions;
    std::vector<std::string> warnings;
};

struct SoundCompletionReport {
    bool success{false};
    bool changed{false};
    std::string message;
    std::vector<std::string> appliedPluginIds;
    SoundCompletionAnalysis before;
    SoundCompletionAnalysis after;
    MasteringReport mastering;
    bool masteringApplied{false};
    std::vector<std::string> warnings;
};

// The curated catalogue is a safe subset of the existing Quantum Audio DSP
// registry. It contains no external DLL/SO entrypoints or manifest executors.
const std::vector<SoundCompletionPlugin>& soundCompletionPluginCatalog() noexcept;

std::string_view soundTargetName(SoundTarget target) noexcept;
SoundCompletionProfile makeSoundCompletionProfile(SoundTarget target);

SoundCompletionAnalysis analyzeSoundForCompletion(const AudioBuffer& audio);
SoundCompletionPlan buildSoundCompletionPlan(
    const AudioBuffer& audio,
    const SoundCompletionProfile& profile = {}
);

// Applies a reviewed plan to a private buffer copy. The source fingerprint
// rejects stale plans; the caller's buffer changes only after every stage passes.
SoundCompletionReport applySoundCompletion(
    const SoundCompletionPlan& plan,
    AudioBuffer& audio
);

// Convenience entry point for an explicit in-app auto-complete action.
SoundCompletionReport autoCompleteSound(
    AudioBuffer& audio,
    const SoundCompletionProfile& profile = {}
);

} // namespace ventu
