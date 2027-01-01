#pragma once

#include "generator.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace ventu {

struct LoudnessAnalysis {
    bool valid{false};
    std::string message;
    std::size_t frames{0};
    std::size_t blockCount{0};
    std::size_t absoluteGatedBlockCount{0};
    std::size_t relativeGatedBlockCount{0};
    std::optional<double> integratedLufs;
    std::optional<double> relativeGateLufs;
};

LoudnessAnalysis analyzeIntegratedLoudness(const AudioBuffer& audio);

} // namespace ventu
