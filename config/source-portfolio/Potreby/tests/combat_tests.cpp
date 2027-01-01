#include "potreby/combat_simulation.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void test_attack_deals_damage() {
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) match.step({}, {});
    require(match.player_two().health == 920, "A successful attack should deal 80 damage");
    require(match.player_two().state == potreby::FighterState::Hitstun,
            "A hit target should enter hitstun");
}

void test_block_prevents_health_damage() {
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    potreby::InputFrame block{};
    block.block = true;
    match.step(attack, block);
    for (int frame = 0; frame < 6; ++frame) match.step({}, block);
    require(match.player_two().health == 1000, "Blocking should prevent health damage");
    require(match.player_two().state == potreby::FighterState::Blockstun,
            "A blocked target should enter blockstun");
}

void test_hitbox_solver_rejects_out_of_range_and_vertical_miss() {
    potreby::CombatSimulation far_match({"A", 100, 1000}, {"B", 800, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    far_match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) far_match.step({}, {});
    require(far_match.player_two().health == 1000, "An out-of-range attack should miss");

    potreby::MoveSpec high_attack{};
    high_attack.hitbox.vertical_offset = 300;
    high_attack.hitbox.height = 20;
    potreby::CombatSimulation vertical_match(
        {"A", 400, 1000}, {"B", 540, 1000}, high_attack);
    vertical_match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) vertical_match.step({}, {});
    require(vertical_match.player_two().health == 1000,
            "A vertically separated hitbox should not contact the hurtbox");
}

void test_pushboxes_keep_fighters_separated() {
    potreby::CombatSimulation match({"A", 500, 1000}, {"B", 500, 1000});
    const auto one = match.player_one();
    const auto two = match.player_two();
    require((two.position - one.position) >= potreby::Position{60},
            "Pushbox solver should separate overlapping fighters");
}

void test_hitstop_freezes_fighter_states_for_exact_ticks() {
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 5; ++frame) match.step({}, {});
    require(match.hitstop_remaining() == 4, "A successful contact should start four hitstop ticks");
    const auto frozen_state = match.player_two().state;
    const auto frozen_health = match.player_two().health;
    for (int frame = 0; frame < 4; ++frame) match.step({}, {});
    require(match.hitstop_remaining() == 0, "Hitstop should end on the declared boundary");
    require(match.player_two().state == frozen_state && match.player_two().health == frozen_health,
            "Fighter state and health should not advance during hitstop");
}

void test_simultaneous_attacks_can_trade() {
    potreby::MoveSpec move{};
    move.damage = 100;
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000}, move);
    potreby::InputFrame attack{};
    attack.attack = true;
    for (int frame = 0; frame < 7; ++frame) match.step(attack, attack);
    require(match.player_one().health == 900 && match.player_two().health == 900,
            "Simultaneous active hitboxes should resolve as a trade");
}

void test_round_stops_after_knockout() {
    potreby::MoveSpec lethal_move{};
    lethal_move.damage = 1000;
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000}, lethal_move);
    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) match.step({}, {});
    require(match.round_over(), "The round should end when a fighter is knocked out");
    const auto final_tick = match.current_frame();
    match.step({}, {});
    require(match.current_frame() == final_tick, "A finished round should not advance");
}

void test_moveset_validator_reports_duplicate_ids_and_invalid_data() {
    potreby::Moveset moveset{};
    moveset.moves = {{"jab", {}}, {"jab", {.startup_frames = 0}}};
    const auto errors = potreby::validate_moveset(moveset);
    require(errors.size() >= 2, "Moveset validator should report duplicate IDs and invalid timing");
}


void test_mirrored_players_resolve_symmetrically() {
    using namespace potreby;
    CombatSimulation normal({"P1", 400, 1000}, {"P2", 540, 1000});
    CombatSimulation mirrored({"P2", 460, 1000}, {"P1", 600, 1000});
    InputFrame attack{};
    attack.attack = true;

    for (int frame = 0; frame < 18; ++frame) {
        normal.step(frame == 0 ? attack : InputFrame{}, {});
        mirrored.step({}, frame == 0 ? attack : InputFrame{});
    }

    const auto normal_target = normal.player_two();
    const auto mirrored_target = mirrored.player_one();
    require(normal_target.health == mirrored_target.health,
            "Mirrored target health must match after exchanging player roles");
    require(normal_target.state == mirrored_target.state,
            "Mirrored target state must match after exchanging player roles");
    require(Position{1000} - normal_target.position == mirrored_target.position,
            "Mirrored target position must reflect across the arena");
}

void test_snapshot_round_trip_and_validation() {
    using namespace potreby;
    CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 4; ++frame) match.step({}, {});

    const FrameSnapshot saved = match.save_state();
    const std::uint64_t saved_hash = match.state_hash();
    match.step({}, {});
    match.load_state(saved);
    require(match.state_hash() == saved_hash,
            "Restoring a frame snapshot must restore the exact authoritative hash");

    FrameSnapshot invalid = saved;
    invalid.player_one.health = -1;
    bool rejected = false;
    try {
        match.load_state(invalid);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "An invalid frame snapshot must be rejected");
    require(match.state_hash() == saved_hash,
            "Rejecting an invalid snapshot must leave state unchanged");
}

void test_rollback_resimulation_matches_clean_run() {
    using namespace potreby;
    CombatSimulation clean({"P1", 400, 1000}, {"P2", 540, 1000});
    CombatSimulation predicted({"P1", 400, 1000}, {"P2", 540, 1000});
    FrameSnapshot rollback_point{};

    const auto input_for = [](int tick) {
        InputFrame one{};
        InputFrame two{};
        one.attack = (tick == 1 || tick == 27 || tick == 58);
        one.move_right = tick >= 12 && tick < 20;
        two.block = tick >= 30 && tick < 37;
        two.move_left = tick >= 45 && tick < 52;
        return std::pair{one, two};
    };

    for (int tick = 1; tick <= 24; ++tick) {
        const auto [one, two] = input_for(tick);
        clean.step(one, two);
        predicted.step(one, two);
    }
    rollback_point = predicted.save_state();

    for (int tick = 25; tick <= 31; ++tick) {
        InputFrame wrong{};
        wrong.attack = true;
        predicted.step(wrong, {});
    }
    predicted.load_state(rollback_point);

    for (int tick = 25; tick <= 70; ++tick) {
        const auto [one, two] = input_for(tick);
        clean.step(one, two);
        predicted.step(one, two);
    }
    require(predicted.state_hash() == clean.state_hash(),
            "Rollback and deterministic re-simulation must match the clean input timeline");
}

} // namespace

int main() {
    try {
        test_attack_deals_damage();
        test_block_prevents_health_damage();
        test_hitbox_solver_rejects_out_of_range_and_vertical_miss();
        test_pushboxes_keep_fighters_separated();
        test_hitstop_freezes_fighter_states_for_exact_ticks();
        test_simultaneous_attacks_can_trade();
        test_round_stops_after_knockout();
        test_moveset_validator_reports_duplicate_ids_and_invalid_data();
        test_mirrored_players_resolve_symmetrically();
        test_snapshot_round_trip_and_validation();
        test_rollback_resimulation_matches_clean_run();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby combat tests passed.\n";
    return 0;
}
