#include "musical_time.hpp"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace ventu::music;

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testLegacyTempoAndMeterFallback() {
    MusicalTimeline timeline;
    std::string error;
    std::uint64_t frame = 0u;
    require(tickToFrame(timeline, TicksPerQuarter * 8u, frame, error),
            "legacy fixed-tempo conversion should succeed");
    require(frame == 4u * timeline.sampleRate, "120 BPM eight beats should span four seconds");

    std::uint64_t tick = 0u;
    require(frameToTick(timeline, frame, tick, error), "frame conversion should round-trip");
    require(tick == TicksPerQuarter * 8u, "frame conversion should recover the source tick");

    MusicalPosition position;
    require(tickToPosition(timeline, TicksPerQuarter * 4u, position, error),
            "fixed-meter bar conversion should succeed");
    require(position.bar == 2u && position.beat == 1u,
            "four quarter notes should begin bar two in 4/4");
}

void testVariableTempoMap() {
    MusicalTimeline timeline;
    timeline.tempoMap = {{0u, 120.0}, {TicksPerQuarter * 4u, 60.0},
                         {TicksPerQuarter * 8u, 90.0}};
    std::string error;
    std::uint64_t frame = 0u;
    require(tickToFrame(timeline, TicksPerQuarter * 10u, frame, error),
            "variable-tempo tick conversion should succeed");
    require(frame == (22u * timeline.sampleRate) / 3u,
            "tempo segments should accumulate exact elapsed seconds");

    std::uint64_t tick = 0u;
    require(frameToTick(timeline, frame, tick, error), "variable-tempo inverse conversion should succeed");
    require(tick == TicksPerQuarter * 10u, "tempo-map inverse should recover its boundary-aligned tick");
    require(!tickToFrame(timeline, MaxTimelineTicks + 1u, frame, error),
            "ticks beyond the project bound must be rejected");
}

void testMeterChangesAndBars() {
    MusicalTimeline timeline;
    timeline.meterMap = {{0u, 4u, 4u}, {TicksPerQuarter * 4u * 4u, 3u, 4u},
                         {TicksPerQuarter * 25u, 6u, 8u}};
    std::string error;
    MusicalPosition position;
    require(tickToPosition(timeline, TicksPerQuarter * 4u * 4u, position, error),
            "meter-change tick should map to a musical position");
    require(position.bar == 5u && position.beat == 1u && position.tickInBeat == 0u,
            "3/4 should begin at bar five after four bars of 4/4");

    std::uint64_t tick = 0u;
    require(positionToTick(timeline, 6u, 3u, 120u, tick, error),
            "bar/beat/tick conversion should accept valid 3/4 position");
    require(tick == TicksPerQuarter * 21u + 120u,
            "bar six, beat three should account for the preceding 4/4 and 3/4 bars");
    require(tickToPosition(timeline, tick, position, error),
            "musical position should convert back to ticks");
    require(position.bar == 6u && position.beat == 3u && position.tickInBeat == 120u,
            "musical position round-trip should be stable");
    require(!positionToTick(timeline, 6u, 4u, 0u, tick, error),
            "beats outside the active meter must be rejected");
}

void testSectionsAndMalformedMaps() {
    MusicalTimeline timeline;
    timeline.sections = {
        {0u, SectionKind::Intro, "Opening"},
        {TicksPerQuarter * 16u, SectionKind::Build, "Rising theme"},
        {TicksPerQuarter * 32u, SectionKind::Impact, "Main impact"},
        {TicksPerQuarter * 48u, SectionKind::Break, "Breakdown"},
        {TicksPerQuarter * 64u, SectionKind::Finale, "Finale"}
    };
    std::string error;
    require(validate(timeline, error), "cinematic section marker plan should validate");

    timeline.tempoMap = {{0u, 120.0}, {TicksPerQuarter * 3u, 100.0},
                         {TicksPerQuarter * 2u, 90.0}};
    require(!validate(timeline, error), "unordered tempo maps must fail closed");

    timeline.tempoMap.clear();
    timeline.meterMap = {{0u, 4u, 4u}, {TicksPerQuarter * 5u, 3u, 4u}};
    require(!validate(timeline, error), "meter changes off a bar boundary must be rejected");

    timeline.meterMap.clear();
    timeline.sections[0].label.clear();
    require(!validate(timeline, error), "section markers require a non-empty label");

    timeline.sections[0].label = "Opening";
    timeline.sections[1].tick = 0u;
    require(!validate(timeline, error), "section markers must be strictly ordered");
}

void testRoundTripAcrossTempoSegments() {
    MusicalTimeline timeline;
    timeline.tempoMap = {{0u, 93.0}, {TicksPerQuarter * 12u, 140.0},
                         {TicksPerQuarter * 32u, 76.0}};
    std::string error;
    for (std::uint64_t tick = 0u; tick <= TicksPerQuarter * 80u; tick += 173u) {
        std::uint64_t frame = 0u;
        std::uint64_t restored = 0u;
        require(tickToFrame(timeline, tick, frame, error), "forward conversion must pass across tempo segments");
        require(frameToTick(timeline, frame, restored, error), "inverse conversion must pass across tempo segments");
        const std::uint64_t distance = tick > restored ? tick - restored : restored - tick;
        require(distance <= 1u, "tick/frame round-trip must remain within one tick");
    }
}
} // namespace

int main() {
    testLegacyTempoAndMeterFallback();
    testVariableTempoMap();
    testMeterChangesAndBars();
    testSectionsAndMalformedMaps();
    testRoundTripAcrossTempoSegments();
    std::cout << "Ventu musical timeline tests passed\n";
    return EXIT_SUCCESS;
}
