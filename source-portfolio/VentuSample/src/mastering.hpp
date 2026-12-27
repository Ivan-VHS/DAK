#pragma once

#include "generator.hpp"

#include <cstddef>
#include <string>

namespace ventu {

struct MasteringOptions {
    bool enabled{false};
    bool removeDc{true};
    int highPassHz{25};
    double inputGainDb{0.0};
    double ceilingDbtp{-1.0};
    double lookaheadMs{5.0};
    double releaseMs{80.0};
    unsigned oversampling{4u};
};

struct MasteringReport {
    bool valid{false};
    bool processed{false};
    std::string message;
    std::size_t frames{0};
    double inputSamplePeak{0.0};
    double outputSamplePeak{0.0};
    double inputTruePeakDbtp{-240.0};
    double outputTruePeakDbtp{-240.0};
    double inputRms{0.0};
    double outputRms{0.0};
    double inputDcOffset{0.0};
    double outputDcOffset{0.0};
    double maxGainReductionDb{0.0};
};

// Offline, linked-channel mastering. The input buffer is changed only when
// validation and processing both succeed. True peak uses windowed-sinc
// interpolation at the requested oversampling factor.
MasteringReport masterAudio(AudioBuffer& audio, const MasteringOptions& options);

} // namespace ventu
