#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ventu::game_audio {

enum class ImpactClass : std::uint8_t {
    Light = 0,
    Heavy = 1,
    Special = 2,
    Guard = 3,
    WallSplat = 4
};

struct ImpactRequest {
    int sample_rate{48000};
    std::uint32_t seed{0x504F5452u};
    std::uint32_t strength_permille{850};
    std::uint32_t duration_ms{1100};
    ImpactClass impact_class{ImpactClass::Heavy};
};

struct ImpactMetrics {
    std::size_t frames{0};
    double sample_peak{0.0};
    double true_peak_estimate{0.0};
    double rms{0.0};
    double dc_offset{0.0};
    double sub_32hz_rms{0.0};
    bool finite{false};
};

struct ImpactRender {
    int sample_rate{0};
    unsigned channels{2};
    std::vector<float> interleaved;
    ImpactMetrics metrics;
    std::string error;

    [[nodiscard]] explicit operator bool() const noexcept {
        return error.empty() && !interleaved.empty() && metrics.finite;
    }
};

// Offline deterministic synthesis. Output is centered, phase-coherent stereo
// float PCM with reserved peak headroom; it never opens an audio device.
class MaxPuritySignalBus {
public:
    [[nodiscard]] static ImpactRender render(const ImpactRequest& request);
};

} // namespace ventu::game_audio
