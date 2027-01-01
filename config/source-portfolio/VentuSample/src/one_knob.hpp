#pragma once

#include "generator.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ventu {

enum class OneKnobProfile : std::uint8_t {
    MixGlue,
    DrumPunch,
    BassControl,
    VocalPresence,
    SamplePolish,
    MasterFinish,
};

struct OneKnobOptions {
    int amount{55}; // 0 is a transparent bypass; 100 is the full profile.
    OneKnobProfile profile{OneKnobProfile::MasterFinish};
    bool loudnessMatch{true};
    double targetLufs{-14.0};
    double truePeakCeilingDbtp{-1.0};
};

struct OneKnobReport {
    bool valid{false};
    bool processed{false};
    std::string message;
    std::size_t frames{0};
    double inputLufs{-240.0};
    double outputLufs{-240.0};
    bool inputLufsAvailable{false};
    bool outputLufsAvailable{false};
    double inputSamplePeak{0.0};
    double outputSamplePeak{0.0};
    double outputTruePeakDbtp{-240.0};
    double compressorGainReductionDb{0.0};
    double transientLiftDb{0.0};
    double limiterGainReductionDb{0.0};
    double loudnessGainAppliedDb{0.0};
    double inputStereoCorrelation{0.0};
    double outputStereoCorrelation{0.0};
    bool stereoCorrelationAvailable{false};
    std::string profileName;
    std::size_t sourceCount{0};
    std::size_t activeStemCount{0};
    std::size_t mutedStemCount{0};
};

struct OneKnobStem {
    std::string name;
    AudioBuffer audio;
    double gainDb{0.0};
    double pan{0.0}; // -1 is left, 0 is center, +1 is right.
    std::size_t startFrame{0};
    bool mute{false};
    bool solo{false};
};

struct OneKnobMixReport {
    bool valid{false};
    std::string message;
    std::size_t sourceCount{0};
    std::size_t activeStemCount{0};
    std::size_t mutedStemCount{0};
    std::size_t outputFrames{0};
    double outputSamplePeak{0.0};
};

// Deterministic offline stem summing. Mono inputs use constant-power panning;
// stereo inputs use balance panning. Mute/solo, gain and start offsets are
// applied before the master bus. The output changes only after validation.
OneKnobMixReport mixOneKnobStems(const std::vector<OneKnobStem>& stems,
                                AudioBuffer& output);

// Convenience path: mix stems, then run the ONE macro and mastering chain.
OneKnobReport processOneKnobMix(const std::vector<OneKnobStem>& stems,
                                AudioBuffer& output,
                                const OneKnobOptions& options,
                                OneKnobMixReport* mixReport = nullptr);

const char* oneKnobProfileName(OneKnobProfile profile) noexcept;

// Transactional offline post-production. The source buffer is replaced only
// after every DSP stage and the final true-peak limiter have succeeded.
OneKnobReport processOneKnob(AudioBuffer& audio, const OneKnobOptions& options);

} // namespace ventu
