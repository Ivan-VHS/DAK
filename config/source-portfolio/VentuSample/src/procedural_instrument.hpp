#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>

namespace ventu {

struct AudioBuffer;

struct ProceduralInstrument {
    std::string id;
    std::string name;
    std::string family;
    int partials{12};
    double inharmonicity{0.0};
    double spectralTilt{0.9};
    double attackMs{8.0};
    double decayMs{900.0};
    double sustain{0.4};
    double releaseMs{450.0};
    double transient{0.15};
    double noise{0.01};
    double body{0.5};
    double breath{0.0};
    double vibratoCents{0.0};
    double vibratoHz{5.0};
    double driftCents{0.0};
    double detuneCents{0.0};
    double stereoSpread{0.35};
};

bool validateProceduralInstrument(const ProceduralInstrument& instrument,
                                  std::string& error);
bool loadProceduralInstrument(const std::filesystem::path& path,
                              ProceduralInstrument& instrument,
                              std::string& error);

// Offline-only voice renderer. All state and random streams are caller-owned;
// the function performs no filesystem, UI, device or network operations.
void addProceduralTone(AudioBuffer& audio, std::size_t startFrame, double frequency,
                       double seconds, double amplitude, double pan, double width,
                       const ProceduralInstrument& instrument, std::mt19937& random);

} // namespace ventu
