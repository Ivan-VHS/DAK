#pragma once

#include "generator.hpp"

#include <cstddef>

namespace ventu {

struct MusicReferenceProfile {
    bool valid{false};
    int estimatedBpm{0};
    double bpmConfidence{0.0};
    int estimatedSwingPercent{50};
    bool swingDetected{false};
    double transientPerSecond{0.0};
    int recommendedDensityPercent{64};
    double peak{0.0};
    double rms{0.0};
    double lowBandPercent{0.0};
    double midBandPercent{0.0};
    double highBandPercent{0.0};
    double stereoWidthPercent{0.0};
    std::size_t frames{0};
    double durationSeconds{0.0};
    std::string error;
};

// Bounded offline inspection of a caller-owned WAV buffer. BPM and swing are
// estimates; key detection is intentionally not implied by this profile.
MusicReferenceProfile analyzeMusicReference(const AudioBuffer& audio);

// Applies only measured timing/density guidance. The caller chooses how much
// of the reference to retain; a zero influence leaves every parameter intact.
Parameters applyMusicReference(const MusicReferenceProfile& reference,
                               const Parameters& current,
                               int influencePercent) noexcept;

} // namespace ventu
