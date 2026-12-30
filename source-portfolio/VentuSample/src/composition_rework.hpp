#pragma once

#include "generator.hpp"

#include <string>
#include <vector>

namespace ventu {

enum class CompositionBlockKind {
    Intro,
    Theme,
    Build,
    Hook,
    Break,
    Return,
    Outro
};

struct CompositionBlock {
    CompositionBlockKind kind{CompositionBlockKind::Theme};
    int firstBar{0};
    int barCount{0};
    int energyPercent{70};
    std::string label;
};

struct CompositionReworkOptions {
    Style style{Style::EastCoast};
    Scale scale{Scale::NaturalMinor};
    int bpm{93};
    int bars{8};
    int sampleRate{44100};
    int rootNote{0};
    int swingPercent{58};
    int energyPercent{72};
    int sourceBlendPercent{48};
    int sourcePitchSemitones{0};
    std::uint32_t seed{250093u};
    bool includeDrums{true};
    bool includeBass{true};
    bool includeChords{true};
    bool includeLead{true};
    bool includeTexture{true};
};

struct CompositionReworkStem {
    std::string name;
    double mixGain{1.0};
    AudioBuffer audio;
};

struct CompositionReworkResult {
    AudioBuffer mix;
    std::vector<CompositionReworkStem> stems;
    std::vector<CompositionBlock> arrangement;
    std::string error;

    explicit operator bool() const noexcept {
        return error.empty() && !mix.samples.empty();
    }
};

std::string validateCompositionRework(const CompositionReworkOptions& options,
                                      const AudioBuffer* source = nullptr);
CompositionReworkResult renderCompositionRework(const CompositionReworkOptions& options,
                                                 const AudioBuffer* source = nullptr);

} // namespace ventu
