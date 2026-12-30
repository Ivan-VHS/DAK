#include "potreby/combat_simulation.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void test_attack_deals_damage() {
    potreby::CombatSimulation match(
        {"A", 400, 1000},
        {"B", 540, 1000}
    );

    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) {
        match.step({}, {});
    }

    require(match.player_two().health == 920, "A successful attack should deal 80 damage");
    require(match.player_two().state == potreby::FighterState::Hitstun,
            "A hit target should enter hitstun");
}

void test_block_prevents_health_damage() {
    potreby::CombatSimulation match(
        {"A", 400, 1000},
        {"B", 540, 1000}
    );

    potreby::InputFrame attack{};
    attack.attack = true;
    potreby::InputFrame block{};
    block.block = true;
    match.step(attack, block);
    for (int frame = 0; frame < 6; ++frame) {
        match.step({}, block);
    }

    require(match.player_two().health == 1000, "Blocking should prevent health damage");
    require(match.player_two().state == potreby::FighterState::Blockstun,
            "A blocked target should enter blockstun");
}

void test_out_of_range_attack_misses() {
    potreby::CombatSimulation match(
        {"A", 100, 1000},
        {"B", 800, 1000}
    );

    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) {
        match.step({}, {});
    }

    require(match.player_two().health == 1000, "An out-of-range attack should miss");
}

void test_round_stops_after_knockout() {
    potreby::MoveSpec lethal_move{};
    lethal_move.damage = 1000;
    potreby::CombatSimulation match(
        {"A", 400, 1000},
        {"B", 540, 1000},
        lethal_move
    );

    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) {
        match.step({}, {});
    }

    require(match.round_over(), "The round should end when a fighter is knocked out");
    const auto final_frame = match.current_frame();
    match.step({}, {});
    require(match.current_frame() == final_frame, "A finished round should not advance");
}

} // namespace

int main() {
    try {
        test_attack_deals_damage();
        test_block_prevents_health_damage();
        test_out_of_range_attack_misses();
        test_round_stops_after_knockout();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }

    std::cout << "All Potreby combat tests passed.\n";
    return 0;
}
