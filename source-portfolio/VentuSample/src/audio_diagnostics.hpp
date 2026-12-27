#pragma once

#include "generator.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace ventu {

struct AudioDiagnostics {
    bool valid{false};
    std::string message;
    std::size_t frames{0};
    std::size_t sampleCount{0};
    std::size_t clippedSamples{0};
    double peak{0.0};
    double rms{0.0};
    double attackWindowRms{0.0};
    std::size_t attackWindowFrames{0};
    double crestDb{0.0};
    double dcOffset{0.0};
    double leftRms{0.0};
    double rightRms{0.0};
    double stereoCorrelation{0.0};
    bool stereoCorrelationValid{false};
    bool silent{true};
};

// attackWindowRms measures the opening 50 ms (or the whole shorter buffer).
// Read-only analysis. A sample is counted as clipped when |sample| reaches
// the supplied linear threshold (1.0 is full scale for normalized PCM).
AudioDiagnostics analyzeAudio(
    const AudioBuffer& audio,
    double clippingThreshold = 0.999
);


struct AudioQualityPolicy {
    double maximumPeak{0.98};
    double maximumAbsDcOffset{0.005};
    std::size_t maximumClippedSamples{0};
    bool requireNonSilent{true};
};

struct AudioQualityFinding {
    std::string code;
    std::string message;
};

struct AudioQualityAssessment {
    bool valid{false};
    bool passed{false};
    std::string message;
    AudioDiagnostics diagnostics;
    std::vector<AudioQualityFinding> findings;
};

// Runs measured audio diagnostics against a repeatable delivery policy.
// It never alters samples or implies that a particular mastering target is universal.
AudioQualityAssessment assessAudioQuality(
    const AudioBuffer& audio,
    const AudioQualityPolicy& policy = AudioQualityPolicy{}
);

} // namespace ventu
