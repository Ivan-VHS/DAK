#include "potreby/combat_simulation.hpp"
#include "potreby/presentation.hpp"

#include <iostream>

int main() {
    using namespace potreby;

    CombatSimulation match(
        {"Player 1", Position{400}, 1000, {}},
        {"Player 2", Position{540}, 1000, {}}
    );

    for (Frame tick = 0; tick < 40 && !match.round_over(); ++tick) {
        InputFrame player_one_input{};
        InputFrame player_two_input{};
        player_one_input.attack = (tick == 0);
        match.step(player_one_input, player_two_input);
    }

    const HudSnapshot hud = make_hud_snapshot(match);
    std::cout << "Potreby | deterministic combat demo\n"
              << "Simulation ticks: " << hud.tick << '\n'
              << hud.player_one.name << ": " << hud.player_one.health << '/'
              << hud.player_one.max_health << " HP, state="
              << to_string(hud.player_one.state) << '\n'
              << hud.player_two.name << ": " << hud.player_two.health << '/'
              << hud.player_two.max_health << " HP, state="
              << to_string(hud.player_two.state) << '\n'
              << "State hash: 0x" << std::hex << match.state_hash() << '\n';
    return 0;
}
