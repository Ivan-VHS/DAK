#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ventu::trill_drill_will {

enum class Mode {
    Trill,
    Drill,
    Hybrid,
};

enum class Role {
    Kick,
    Snare,
    Hat,
    Bass,
    Melody,
    Accent,
};

struct Request {
    Mode mode{Mode::Hybrid};
    int bpm{140};
    int bars{8};
    int swingPercent{56};
    std::uint32_t seed{0x54525731u};
};

struct Event {
    std::uint32_t tick{0};
    Role role{Role::Kick};
    std::uint8_t velocity{100};
    std::string articulation;

    bool operator==(const Event&) const = default;
};

struct Section {
    std::string name;
    std::uint32_t startTick{0};
    std::uint32_t endTick{0};
    double targetDensity{0.0};
    double tension{0.0};
};

struct Plan {
    Mode mode{Mode::Hybrid};
    int bpm{140};
    int bars{8};
    int swingPercent{56};
    std::uint32_t seed{0};
    std::uint32_t ticksPerQuarter{960};
    std::uint32_t totalTicks{0};
    std::vector<Section> sections;
    std::vector<Event> events;
};

// Returns an empty string when the request is valid.
std::string validateRequest(const Request& request);

// Builds an original event-map and arrangement arc. This module does not
// render PCM, start a device, or invoke a real-time audio callback.
Plan buildPlan(const Request& request);

const char* modeName(Mode mode) noexcept;
const char* roleName(Role role) noexcept;

} // namespace ventu::trill_drill_will
