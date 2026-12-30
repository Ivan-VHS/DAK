#pragma once

#include "generator.hpp"

#include <filesystem>
#include <string>

namespace ventu {

struct ReferenceAnalysis {
    int estimatedBpm{93};
    int rootNote{0};
    Scale scale{Scale::NaturalMinor};
    int recommendedSwingPercent{58};
    int recommendedDensityPercent{64};
    int recommendedGritPercent{22};
    int recommendedSaturationPercent{24};
    int recommendedStereoPercent{72};
    double tempoConfidence{0.0};
    double grooveConfidence{0.0};
    double keyConfidence{0.0};
    double transientsPerSecond{0.0};
    double lowBandRatio{0.0};
    double midBandRatio{0.0};
    double highBandRatio{0.0};
    double stereoCorrelation{0.0};
    std::size_t analyzedFrames{0};
    int sampleRate{0};
};

struct ReferenceApplyOptions {
    bool matchTempo{true};
    bool matchKey{true};
    bool matchGroove{true};
    bool matchTexture{true};
    bool useReferenceAsChopSource{true};
    int referenceMixPercent{28};
};

bool analyzeReference(const AudioBuffer& audio, ReferenceAnalysis& result,
                      std::string& error);
bool analyzeReferenceFile(const std::filesystem::path& path,
                          ReferenceAnalysis& result, std::string& error);
void applyReference(const ReferenceAnalysis& reference, Parameters& parameters,
                    const ReferenceApplyOptions& options = {});

} // namespace ventu
