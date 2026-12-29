#include "potreby/combat_simulation.hpp"

#include <iostream>

int main() {
    using namespace potreby;

    CombatSimulation match(
        {"Player 1", 400, 1000},
        {"Player 2", 540, 1000}
    );

    for (Frame frame = 0; frame < 40 && !match.round_over(); ++frame) {
        InputFrame player_one_input{};
        InputFrame player_two_input{};
        player_one_input.attack = (frame == 0);
        match.step(player_one_input, player_two_input);
    }

    const FighterView one = match.player_one();
    const FighterView two = match.player_two();

    std::cout << "Potreby | headless combat demo\n"
              << "Simulation frames: " << match.current_frame() << '\n'
              << one.name << ": " << one.health << '/' << one.max_health
              << " HP, state=" << to_string(one.state) << '\n'
              << two.name << ": " << two.health << '/' << two.max_health
              << " HP, state=" << to_string(two.state) << '\n';

    return 0;
}
