#include "triad_arcade_rules.hpp"

#include <cstdlib>
#include <iostream>

using dak::games::triad::Phase;
using dak::games::triad::State;
using dak::games::triad::advance;
using dak::games::triad::newGame;
using dak::games::triad::phaseForTick;
using dak::games::triad::stateValid;

namespace {
bool check(bool condition, const char *message)
{
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
}

int main()
{
    bool ok = true;
    const State initial = newGame();
    ok &= check(stateValid(initial), "initial state is valid");
    ok &= check(phaseForTick(0) == Phase::Orbit, "circuit begins in Orbit");
    ok &= check(phaseForTick(1080) == Phase::Overdrive, "Overdrive begins after 18 seconds");
    ok &= check(phaseForTick(2160) == Phase::Circus, "Circus begins after 36 seconds");
    ok &= check(phaseForTick(3240) == Phase::Orbit, "all three equal acts repeat after 54 seconds");

    State orbit = advance(initial, false);
    ok &= check(orbit.orbitTargetActive && orbit.orbitTargetHealth == 1,
                "first orbital target appears at the opening beat");
    orbit = advance(orbit, true);
    ok &= check(!orbit.orbitTargetActive && orbit.score > 1,
                "one pulse clears a regular orbital target");
    const auto scoreAfterHit = orbit.score;
    orbit = advance(orbit, true);
    ok &= check(orbit.score == scoreAfterHit + 1,
                "holding the button does not repeat the pulse action");

    State boss = initial;
    boss.tick = 600;
    boss.phaseTick = 600;
    boss.score = 10;
    boss = advance(boss, false);
    ok &= check(boss.orbitTargetActive && boss.orbitTargetHealth == 3,
                "every fifth orbital gate spawns a three-hit boss core");
    boss = advance(boss, true);
    ok &= check(boss.orbitTargetHealth == 2, "one pulse damages the boss once");

    State road;
    road.tick = 1080;
    road.phase = Phase::Overdrive;
    road.phaseTick = 0;
    road = advance(road, true);
    ok &= check(road.lane == 2 && road.driftTicks > 0,
                "the pulse shifts one lane and starts the drift window");

    State circus;
    circus.tick = 2160;
    circus.phase = Phase::Circus;
    circus.phaseTick = 0;
    circus = advance(circus, true);
    ok &= check(circus.gravity == -1 && circus.verticalVelocity < 0,
                "the pulse flips gravity and launches the acrobat upward");

    State hit = initial;
    hit.orbitTargetActive = true;
    hit.orbitTargetHealth = 1;
    hit.phaseTick = 119;
    hit.tick = 119;
    hit = advance(hit, false);
    ok &= check(hit.lives == 2, "an uncleared orbital gate costs one shared life");

    State first = newGame();
    State second = newGame();
    for (int i = 0; i < 500; ++i) {
        const bool pulse = (i % 71) == 0;
        first = advance(first, pulse);
        second = advance(second, pulse);
    }
    ok &= check(first.tick == second.tick && first.score == second.score
                && first.lives == second.lives && first.phase == second.phase,
                "equal input streams replay deterministically");

    if (!ok) return EXIT_FAILURE;
    std::cout << "TRI//SHIFT rules passed: fixed 60 Hz, three equal acts, single pulse, replay determinism.\n";
    return EXIT_SUCCESS;
}
