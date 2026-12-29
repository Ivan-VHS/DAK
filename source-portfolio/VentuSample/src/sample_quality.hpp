#pragma once

#include "generator.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ventu {

enum class SampleQualityGrade {
    Rejected,
    NeedsWork,
    Usable,
    Strong,
    Excellent
};

enum class SampleQualitySeverity {
    Info,
    Warning,
    Error
};

struct SampleQualityIssue {
    std::string code;
    SampleQualitySeverity severity{SampleQualitySeverity::Info};
    std::string dimension;
    std::string message;
    std::string recommendation;
};

struct SampleQualityProfile {
    double clippingThreshold{0.999};
    double maximumDcOffset{0.005};
    double truePeakCeilingDbtp{-1.0};
    double monoCorrelationFloor{-0.25};
    double minimumRmsDbfs{-60.0};
    double minimumDurationSeconds{0.01};
    double maximumDurationSeconds{600.0};
    std::optional<double> targetIntegratedLufs;
    double loudnessToleranceDb{4.0};
    unsigned passingScore{75u};
};

struct SampleQualityOptions {
    // A ceiling, not a promise to burn the full budget. Stable reports stop early.
    std::uint64_t maxRounds{654u};
    unsigned stableRounds{3u};
};

struct SampleSpectrumReport {
    bool valid{false};
    double centroidHz{0.0};
    double flatness{0.0};
    // Sub, low, mid, upper-mid, and air energy ratios.
    std::array<double, 5> bandEnergyRatio{};
};

struct SampleQualityReport {
    bool valid{false};
    bool passed{false};
    bool converged{false};
    bool roundSafetyCapReached{false};
    std::string message;
    std::uint64_t requestedRoundBudget{0u};
    unsigned roundsExecuted{0u};
    unsigned technicalScore{0u};
    SampleQualityGrade grade{SampleQualityGrade::Rejected};

    int sampleRate{0};
    int channels{0};
    std::size_t frames{0u};
    double durationSeconds{0.0};
    double samplePeakDbfs{-120.0};
    double truePeakDbtp{-120.0};
    double rmsDbfs{-120.0};
    double crestDb{0.0};
    double dcOffset{0.0};
    double clippingRatio{0.0};
    double attackToBodyRatio{0.0};
    double stereoCorrelation{0.0};
    bool stereoCorrelationValid{false};
    double monoFoldDownRmsRatio{0.0};
    bool monoFoldDownAvailable{false};
    std::optional<double> integratedLufs;
    SampleSpectrumReport spectrum;
    std::vector<SampleQualityIssue> issues;
};

// Read-only, local analysis. The source AudioBuffer is never modified.
// maxRounds is a bounded ceiling in [654, 6548531251]; the deterministic
// audit exits after stableRounds matching reports, with an eight-pass hard cap.
SampleQualityReport analyzeSampleQuality(
    const AudioBuffer& audio,
    const SampleQualityProfile& profile = {},
    const SampleQualityOptions& options = {}
);

bool validateSampleQualitySettings(
    const SampleQualityProfile& profile,
    const SampleQualityOptions& options,
    std::string& error
);

const char* toString(SampleQualityGrade grade) noexcept;
const char* toString(SampleQualitySeverity severity) noexcept;

} // namespace ventu
