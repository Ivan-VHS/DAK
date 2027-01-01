#include "trill_drill_will.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace ventu::trill_drill_will;

namespace {
void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void deterministic_event_map()
{
    Request request;
    request.mode = Mode::Hybrid;
    request.bpm = 142;
    request.bars = 8;
    request.seed = 0x12345678u;
    const auto first = buildPlan(request);
    const auto second = buildPlan(request);

    require(first.events.size() == second.events.size(),
            "same seed and request should produce the same event count");
    for (std::size_t index = 0; index < first.events.size(); ++index) {
        const auto& left = first.events[index];
        const auto& right = second.events[index];
        require(left.tick == right.tick && left.role == right.role &&
                    left.velocity == right.velocity &&
                    left.articulation == right.articulation,
                "same seed and request should produce identical events");
    }
}

void arrangement_sections_cover_the_full_timeline()
{
    Request request;
    request.bars = 16;
    const auto plan = buildPlan(request);
    require(!plan.sections.empty(), "multi-bar plan should include arrangement sections");
    require(plan.sections.front().startTick == 0u, "first section should start at tick zero");
    require(plan.sections.back().endTick == plan.totalTicks,
            "last section should end at the full timeline boundary");
    for (std::size_t index = 1; index < plan.sections.size(); ++index) {
        require(plan.sections[index - 1].endTick == plan.sections[index].startTick,
                "arrangement sections should be contiguous and non-overlapping");
    }
}

void modes_produce_distinct_patterns()
{
    Request trill;
    trill.mode = Mode::Trill;
    trill.seed = 991u;
    Request drill = trill;
    drill.mode = Mode::Drill;
    Request hybrid = trill;
    hybrid.mode = Mode::Hybrid;

    const auto trillPlan = buildPlan(trill);
    const auto drillPlan = buildPlan(drill);
    const auto hybridPlan = buildPlan(hybrid);
    require(trillPlan.events != drillPlan.events,
            "Trill and Drill modes should produce distinct event maps");
    require(hybridPlan.events != trillPlan.events &&
                hybridPlan.events != drillPlan.events,
            "Hybrid should combine ideas without copying either complete pattern");
}

void events_are_sorted_and_bounded()
{
    Request request;
    request.bars = 4;
    request.swingPercent = 68;
    const auto plan = buildPlan(request);
    require(std::is_sorted(plan.events.begin(), plan.events.end(),
        [](const Event& left, const Event& right) {
            if (left.tick != right.tick) return left.tick < right.tick;
            if (left.role != right.role) return left.role < right.role;
            return left.articulation < right.articulation;
        }), "events should be sorted by tick, role and articulation");
    for (const auto& event : plan.events) {
        require(event.tick < plan.totalTicks, "event tick must stay inside the timeline");
        require(event.velocity >= 1u && event.velocity <= 127u,
                "event velocity must fit the MIDI velocity range");
    }
}

void invalid_requests_are_rejected()
{
    Request request;
    request.bpm = 181;
    require(!validateRequest(request).empty(), "BPM beyond the contract should be rejected");
    bool threw = false;
    try {
        (void)buildPlan(request);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "buildPlan should reject invalid requests");

    request = Request{};
    request.bars = 65;
    require(!validateRequest(request).empty(), "bar count beyond the contract should be rejected");
    request = Request{};
    request.swingPercent = 70;
    require(!validateRequest(request).empty(), "swing beyond the contract should be rejected");
}
} // namespace

int main()
{
    deterministic_event_map();
    arrangement_sections_cover_the_full_timeline();
    modes_produce_distinct_patterns();
    events_are_sorted_and_bounded();
    invalid_requests_are_rejected();
    return 0;
}
