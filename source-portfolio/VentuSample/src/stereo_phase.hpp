#pragma once

#include "generator.hpp"

#include <cstddef>
#include <string>

namespace ventu {

struct StereoPhaseReport {
    bool valid{false};
    std::string message;
    std::size_t frames{0};
    std::size_t windowsAnalyzed{0};
    std::size_t windowsSkipped{0};
    std::size_t antiPhaseWindows{0};
    double minCorrelation{0.0};
    double meanCorrelation{0.0};
    double maxCorrelation{0.0};
    bool phaseRisk{false};
};

// Read-only, windowed correlation of the first two channels.
// A window with constant/near-silent channels is skipped, not guessed.
StereoPhaseReport analyzeStereoPhase(
    const AudioBuffer& audio,
    std::size_t windowFrames = 2048,
    double antiPhaseThreshold = -0.25
);

} // namespace ventu
