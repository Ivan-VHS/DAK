#pragma once

#include "audio_suite.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

enum class LiveHumanizerFamily : unsigned char {
    Timing, Pitch, Dynamics, Saturation, Filter, Space, Modulation
};

// P1-P4 preserve the source document's 0..100 defaults. The source only
// specifies P5's default (-0.5), not its range; the adapter accepts -1..1.
// The source does not name these five controls.
struct LiveHumanizerParameters {
    float p1{15.0f};
    float p2{20.0f};
    float p3{10.0f};
    float p4{5.0f};
    float p5{-0.5f};
};

struct LiveHumanizerDescriptor {
    unsigned short index{};
    std::string_view id;
    std::string_view name;
    std::string_view descriptionRu;
    LiveHumanizerFamily family{};
    LiveHumanizerParameters defaults;
};

struct LiveHumanizerChainItem {
    std::string moduleId;
    LiveHumanizerParameters parameters;
};

const std::array<LiveHumanizerDescriptor, 133>& liveHumanizerCatalog() noexcept;
const LiveHumanizerDescriptor* findLiveHumanizer(std::string_view idOrName) noexcept;
std::string_view liveHumanizerFamilyName(LiveHumanizerFamily family) noexcept;

// Offline stereo float DSP. A chain is transactional: on failure, buffer is
// left byte-for-byte unchanged. This is not a MIDI event editor or a real-time
// plug-in callback.
bool processLiveHumanizer(AudioSuiteBuffer& buffer, std::string_view idOrName,
                          const LiveHumanizerParameters& parameters,
                          std::string& error);
bool processLiveHumanizerChain(AudioSuiteBuffer& buffer,
                               const std::vector<LiveHumanizerChainItem>& chain,
                               std::string& error);

} // namespace ventu
