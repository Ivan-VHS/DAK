#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ventu::music {

inline constexpr std::uint64_t TicksPerQuarter = 960u;
inline constexpr std::uint64_t MaxTimelineTicks = TicksPerQuarter * 4u * 8192u;
inline constexpr std::size_t MaxTempoChanges = 1024u;
inline constexpr std::size_t MaxMeterChanges = 256u;
inline constexpr std::size_t MaxSectionMarkers = 8192u;

enum class SectionKind : std::uint8_t {
    Intro, Theme, Build, Impact, Break, Finale, Outro, Custom
};

struct TempoPoint final {
    std::uint64_t tick{0u};
    double bpm{120.0};
};

struct MeterPoint final {
    std::uint64_t tick{0u};
    unsigned numerator{4u};
    unsigned denominator{4u};
};

struct SectionMarker final {
    std::uint64_t tick{0u};
    SectionKind kind{SectionKind::Custom};
    std::string label;
};

struct MusicalPosition final {
    std::uint64_t bar{1u};
    unsigned beat{1u};
    std::uint16_t tickInBeat{0u};
};

struct MusicalTimeline final {
    unsigned sampleRate{48000u};
    double fallbackTempo{120.0};
    unsigned fallbackNumerator{4u};
    unsigned fallbackDenominator{4u};
    std::vector<TempoPoint> tempoMap;
    std::vector<MeterPoint> meterMap;
    std::vector<SectionMarker> sections;
};

// Empty maps preserve a simple fixed-tempo/fixed-meter timeline.
[[nodiscard]] bool validate(const MusicalTimeline& timeline, std::string& error);
[[nodiscard]] bool tickToFrame(const MusicalTimeline& timeline, std::uint64_t tick,
                               std::uint64_t& frame, std::string& error);
[[nodiscard]] bool frameToTick(const MusicalTimeline& timeline, std::uint64_t frame,
                               std::uint64_t& tick, std::string& error);
[[nodiscard]] bool tickToPosition(const MusicalTimeline& timeline, std::uint64_t tick,
                                  MusicalPosition& position, std::string& error);
[[nodiscard]] bool positionToTick(const MusicalTimeline& timeline, std::uint64_t bar,
                                  unsigned beat, std::uint16_t tickInBeat,
                                  std::uint64_t& tick, std::string& error);

} // namespace ventu::music
