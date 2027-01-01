#include "triad_arcade_rules.hpp"

#include <cstdlib>
#include <iostream>

using dak::games::triad::State;
using dak::games::triad::advance;
using dak::games::triad::bossGate;
using dak::games::triad::ceilingGate;
using dak::games::triad::hazardLane;
using dak::games::triad::newGame;
using dak::games::triad::stateValid;
using dak::games::triad::kAllCleanMask;
using dak::games::triad::kCircusMask;
using dak::games::triad::kOrbitMask;
using dak::games::triad::kRoadMask;

namespace {
bool check(bool condition, const char *message)
{
    if (!condition) std::cerr << "FAIL: " << message << '\\n';
    return condition;
}
}

int main()
{
    bool ok = true;
    const State initial = newGame();
    ok &= check(stateValid(initial), "initial state is valid");
    ok &= check(hazardLane(0) == 1 && hazardLane(1) == 0
                && hazardLane(2) == 2, "road hazard cycles deterministically across three lanes");
    ok &= check(ceilingGate(0) && !ceilingGate(1), "circus gates alternate ceiling and floor");
    ok &= check(!bossGate(0) && bossGate(4) && bossGate(9),
                "multi-hit orbital boss appears on every fifth gate");

    // One rising edge executes radial fire, lane shift and gravity inversion together.
    State pulse = advance(initial, true);
    ok &= check(pulse.lane == 2, "one pulse moves the racer one lane");
    ok &= check(pulse.gravity == -1 && pulse.verticalVelocity < 0,
                "the same pulse flips gravity and launches the acrobat");
    ok &= check(pulse.pulseFlashTicks > 0, "the same pulse fires the radial weapon");
    const State held = advance(pulse, true);
    ok &= check(held.lane == pulse.lane && held.gravity == pulse.gravity,
                "holding the button does not repeat lane or gravity actions");

    // All three hazards spawn in parallel and can all be cleared in the same gate.
    State run = newGame();
    run = advance(run, false); // Tick 1: orbit target, road obstacle and circus gate.
    ok &= check(run.orbitTargetActive && run.orbitTargetHealth == 1,
                "regular orbit target spawns alongside road and circus hazards");
    ok &= check(hazardLane(0) == 1 && ceilingGate(0),
                "first gate exposes a shared road lane and high circus gate");

    run = advance(run, true);   // Tick 2: fire, shift and flip up.
    run = advance(run, false);  // Release.
    for (int tick = 0; tick < 26; ++tick) run = advance(run, false); // Reach tick 29.
    run = advance(run, true);   // Tick 30: flip gravity back and shift to the safe lane.
    run = advance(run, false);
    for (int tick = 0; tick < 89; ++tick) run = advance(run, false);

    ok &= check(run.tick == 120, "first gate closes at exactly 120 fixed ticks");
    ok &= check((run.lastCleanMask & kOrbitMask) != 0U,
                "orbital pulse clear is scored independently");
    ok &= check((run.lastCleanMask & kRoadMask) != 0U,
                "lane change is scored independently");
    ok &= check((run.lastCleanMask & kCircusMask) != 0U,
                "gravity route is scored independently");
    ok &= check(run.lastCleanMask == kAllCleanMask && run.lastHitMask == 0,
                "all three systems can be cleared in one shared gate");
    ok &= check(run.lives == 3 && run.score > 100,
                "clean combined play retains shared health and awards shared score");
    ok &= check(run.shieldTicks == 180 && run.nitroCharge == 30,
                "perfect triad gates grant an orbital shield and clean road gates charge nitro");
    ok &= check(stateValid(run), "gate resolution preserves state invariants");

    State boss = newGame();
    boss.tick = 480;
    boss.gateTick = static_cast<std::uint16_t>(boss.tick % 120U);
    boss = advance(boss, false);
    ok &= check(boss.orbitTargetActive && boss.orbitTargetHealth == 3,
                "fifth shared gate spawns a three-hit orbital boss");
    boss = advance(boss, true);
    ok &= check(boss.orbitTargetHealth == 2 && boss.lane == 2 && boss.gravity == -1,
                "one pulse damages boss, changes lane and flips gravity together");

    State hit = newGame();
    hit.orbitTargetActive = true;
    hit.orbitTargetHealth = 1;
    hit.orbitCleared = false;
    hit.tick = 119;
    hit.gateTick = 119;
    hit.lane = 1;
    hit = advance(hit, false);
    ok &= check(hit.lives == 2 && hit.lastHitMask != 0U,
                "a missed combined gate costs one shared life, not one per failed layer");

    State nitro = newGame();
    nitro.tick = 119;
    nitro.gateTick = 119;
    nitro.lane = 2;
    nitro.orbitCleared = true;
    nitro.nitroCharge = 70;
    nitro.driftTicks = 18;
    nitro = advance(nitro, false);
    ok &= check(nitro.nitroCharge == 0 && nitro.nitroTicks == 90,
                "a full clean-pass nitro meter automatically starts a bounded boost");

    State acceleration = newGame();
    acceleration.tick = 299;
    acceleration.gateTick = static_cast<std::uint16_t>(acceleration.tick % 120U);
    acceleration = advance(acceleration, false);
    ok &= check(acceleration.speed == 9,
                "the endless racer accelerates automatically every five seconds");

    State shield = newGame();
    shield.tick = 120;
    shield.gateTick = 0;
    shield.shieldTicks = 180;
    for (int tick = 0; tick < 120; ++tick) shield = advance(shield, false);
    ok &= check(shield.lives == 3 && shield.shieldTicks == 0 && shield.lastHitMask != 0U,
                "a shared orbital shield absorbs one failed combined checkpoint");

    State first = newGame();
    State second = newGame();
    for (int tick = 0; tick < 1200; ++tick) {
        const bool pulseDown = (tick % 37) == 0;
        first = advance(first, pulseDown);
        second = advance(second, pulseDown);
    }
    ok &= check(first.tick == second.tick && first.score == second.score
                && first.lives == second.lives && first.lane == second.lane
                && first.gravity == second.gravity
                && first.orbitTargetHealth == second.orbitTargetHealth,
                "identical input streams produce identical combined runs");

    if (!ok) return EXIT_FAILURE;
    std::cout << "TRI//SHIFT integrated rules passed: radial fire + lane shift + gravity flip, "
                 "three parallel hazards, shared score and health.\\n";
    return EXIT_SUCCESS;
}
