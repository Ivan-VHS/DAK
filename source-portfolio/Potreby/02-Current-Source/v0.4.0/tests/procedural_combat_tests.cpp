#include "procedural_combat.hpp"

#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <limits>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

ProceduralCombatConfig config(int first_x = 400, int second_x = 470)
{
    ProceduralCombatConfig value{};
    value.player_one = {"One", 1000, 70, 86, 7, 100};
    value.player_two = {"Two", 1000, 65, 82, 7, 100};
    value.player_one_start_x = first_x;
    value.player_two_start_x = second_x;
    value.min_cell_seconds = 5;
    value.max_cell_seconds = 5;
    value.seed = 12345;
    return value;
}

ProceduralCombat::Plan all(CombatAction action)
{
    ProceduralCombat::Plan plan{};
    plan.fill(action);
    return plan;
}

void test_limb_side_sequences_alternate_independently()
{
    bool next_hand_right = true;
    bool next_foot_right = true;
    require(nextLimbSide(next_hand_right) == LimbSide::Right,
            "the first hand strike must use the right hand");
    require(nextLimbSide(next_hand_right) == LimbSide::Left,
            "the second hand strike must use the left hand");
    require(nextLimbSide(next_hand_right) == LimbSide::Right,
            "hand sequence must alternate back to the right hand");
    require(nextLimbSide(next_foot_right) == LimbSide::Right,
            "the first kick must use the right leg");
    require(nextLimbSide(next_foot_right) == LimbSide::Left,
            "the second kick must use the left leg");
    require(next_hand_right && next_foot_right,
            "hand and leg alternation state must remain independent");
}

void test_eight_slots_and_three_action_vocabulary()
{
    ProceduralCombat combat;
    combat.start(config(), all(CombatAction::Hand), all(CombatAction::Guard));
    require(combat.active(), "Both locked plans should start the round");
    require(combat.current_cell() == 0, "The first cell should be active");
    require(combat.procedures_started(0) == 1, "The first procedure starts with the cell");
    require(std::string(ProceduralCombat::action_name(CombatAction::Hand)) == "HAND",
            "Hand action label should be stable");
    require(ProceduralCombat::action_code(CombatAction::Foot) == 'K',
            "Foot action code should map to the existing input vocabulary");
}

void test_each_cell_has_fifteen_procedural_phases()
{
    ProceduralCombat combat;
    combat.start(config(), all(CombatAction::Guard), all(CombatAction::Guard));
    combat.step_ticks(300);
    require(combat.procedures_started(0) == kProceduresPerCell,
            "A five-second cell must start exactly fifteen procedures");
    require(combat.current_cell() == 1,
            "The next cell starts after the configured five-second duration");
    require(combat.procedures_started(1) == 1,
            "The first procedure of the next cell starts immediately");
}

void test_random_cell_windows_stay_within_five_to_fifteen_seconds()
{
    auto value = config(400, 900);
    value.max_cell_seconds = 15;
    ProceduralCombat combat;
    combat.start(value, all(CombatAction::Guard), all(CombatAction::Guard));

    for (std::size_t cell = 0; cell < kCombatCellCount; ++cell) {
        const int duration = combat.current_cell_duration_ticks();
        require(duration >= 5 * kCombatTicksPerSecond &&
                duration <= 15 * kCombatTicksPerSecond,
                "Every seeded cell window must remain inside the 5–15 second contract");
        combat.step_ticks(static_cast<std::size_t>(duration));
        require(combat.procedures_started(cell) == kProceduresPerCell,
                "Every full cell window must emit all fifteen procedure phases");
    }
    require(combat.finished(), "Eight generated cell windows should complete the round");
}

void test_guard_blocks_a_real_hitbox_without_health_damage()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(90);
    require(combat.player_two().health == 1000,
            "A guarding fighter must not lose health when the hitbox connects");
    bool blocked = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::AttackBlocked) blocked = true;
    }
    require(blocked, "A real contact against guard should emit a block event");
}

void test_out_of_range_attacks_do_not_invent_damage()
{
    ProceduralCombat combat;
    combat.start(config(100, 1180), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(60);
    require(combat.player_two().health == 1000,
            "No hurtbox intersection means no damage");
}

void test_connected_hit_reduces_health()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Hand));
    combat.step_ticks(30);
    require(combat.player_one().health < 1000 || combat.player_two().health < 1000,
            "An unblocked contact inside the hitbox should deal damage");
}

void test_neighbor_cells_unlock_a_combo()
{
    auto first = all(CombatAction::Guard);
    first[0] = CombatAction::Hand;
    first[1] = CombatAction::Hand;
    first[2] = CombatAction::Foot;
    ProceduralCombat combat;
    combat.start(config(400, 900), first, all(CombatAction::Guard));
    combat.step_ticks(300);
    bool combo = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::ComboActivated &&
            event.message.find("CROSS-STEP FINISH") != std::string::npos) combo = true;
    }
    require(combo, "Hand-Hand-Foot neighbours should activate the route at the middle cell");
}

void test_guard_combo_triggers_interrupting_counter()
{
    auto first = all(CombatAction::Hand);
    first[1] = CombatAction::Guard;
    first[2] = CombatAction::Hand;
    ProceduralCombat combat;
    combat.start(config(400, 470), first, all(CombatAction::Hand));
    combat.step_ticks(650);

    bool combo = false;
    bool counter = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::ComboActivated &&
            event.message.find("GUARD COUNTER") != std::string::npos) combo = true;
        if (event.type == CombatEventType::CounterConnected) counter = true;
    }
    require(combo, "Hand-Guard-Hand neighbours should arm a guard counter");
    require(counter, "A blocked attack must trigger the neighbour-cell counter");
}

void test_pushboxes_prevent_fighter_body_overlap()
{
    ProceduralCombat combat;
    combat.start(config(400, 400), all(CombatAction::Hand), all(CombatAction::Hand));
    combat.step_ticks(1);
    const int gap = std::abs(combat.player_two().x - combat.player_one().x);
    require(gap >= 48, "Fighter body pushboxes must keep the two bodies from overlapping");
}

void test_eight_cells_end_the_round()
{
    ProceduralCombat combat;
    combat.start(config(400, 900), all(CombatAction::Guard), all(CombatAction::Guard));
    combat.step_ticks(2400);
    require(combat.finished(), "Eight five-second cells should finish the round after 2400 ticks");
    require(combat.completed_cells() == 8, "A full round contains exactly eight cells");
}

void test_seed_replays_the_same_outcome()
{
    ProceduralCombat first;
    ProceduralCombat second;
    auto one = all(CombatAction::Hand);
    auto two = all(CombatAction::Foot);
    first.start(config(300, 950), one, two);
    second.start(config(300, 950), one, two);
    first.step_ticks(720);
    second.step_ticks(720);
    require(first.player_one().health == second.player_one().health &&
            first.player_two().health == second.player_two().health &&
            first.player_one().x == second.player_one().x &&
            first.player_two().x == second.player_two().x &&
            first.current_cell() == second.current_cell() &&
            first.current_procedure() == second.current_procedure(),
            "Identical seeds and plans must produce identical simulation states");
}

void test_invalid_fighter_stats_and_actions_are_rejected()
{
    auto bad_stats = config();
    bad_stats.player_one.hand_damage = -1;
    ProceduralCombat first;
    bool stats_rejected = false;
    try {
        first.start(bad_stats, all(CombatAction::Guard), all(CombatAction::Guard));
    } catch (const std::invalid_argument&) {
        stats_rejected = true;
    }
    require(stats_rejected, "Negative fighter damage must be rejected before simulation");

    auto invalid_plan = all(CombatAction::Guard);
    invalid_plan[3] = static_cast<CombatAction>(255);
    ProceduralCombat second;
    bool action_rejected = false;
    try {
        second.start(config(), invalid_plan, all(CombatAction::Guard));
    } catch (const std::invalid_argument&) {
        action_rejected = true;
    }
    require(action_rejected, "Unknown combat actions must be rejected before simulation");
}

void test_advance_caps_catch_up_and_ignores_invalid_time()
{
    ProceduralCombat combat;
    combat.start(config(400, 900), all(CombatAction::Guard), all(CombatAction::Guard));
    combat.advance(5.0);
    require(combat.current_cell_elapsed_ticks() == 15,
            "A stalled frame must advance by at most fifteen fixed ticks");
    combat.advance(std::numeric_limits<double>::quiet_NaN());
    combat.advance(-1.0);
    require(combat.current_cell_elapsed_ticks() == 15,
            "Non-finite and negative elapsed time must be ignored");
}

void test_block_contact_freezes_fighter_state_for_hitstop()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(7);
    require(combat.hitstop_ticks() > 0,
            "A confirmed block contact must enter a short hit-stop window");
    const int attack_frame = combat.player_one().attack_elapsed_ticks;
    combat.step_ticks(1);
    require(combat.player_one().attack_elapsed_ticks == attack_frame,
            "Fighter attack frames must freeze while hit-stop is active");
}

void test_one_hundred_headless_rounds_complete_all_cells()
{
    for (std::uint32_t seed = 1; seed <= 100u; ++seed) {
        auto value = config(360, 920);
        value.max_cell_seconds = 15;
        value.seed = seed;
        ProceduralCombat combat;
        const auto guarded_plan = all(CombatAction::Guard);
        combat.start(value, guarded_plan, guarded_plan);

        while (combat.active()) {
            const auto cell = static_cast<std::size_t>(combat.current_cell());
            const int remaining = combat.current_cell_duration_ticks() -
                                  combat.current_cell_elapsed_ticks();
            require(remaining > 0, "An active cell must have remaining fixed ticks");
            combat.step_ticks(static_cast<std::size_t>(remaining));
            require(combat.procedures_started(cell) == kProceduresPerCell,
                    "Every completed cell must execute fifteen procedures");
        }

        require(combat.finished() && combat.completed_cells() == 8,
                "Each seeded headless round must finish all eight cells");
        require(combat.player_one().health == value.player_one.max_health &&
                combat.player_two().health == value.player_two.max_health,
                "Guard-only headless rounds must not invent damage");
    }
}

} // namespace

int main()
{
    try {
        test_limb_side_sequences_alternate_independently();
        test_eight_slots_and_three_action_vocabulary();
        test_each_cell_has_fifteen_procedural_phases();
        test_random_cell_windows_stay_within_five_to_fifteen_seconds();
        test_guard_blocks_a_real_hitbox_without_health_damage();
        test_out_of_range_attacks_do_not_invent_damage();
        test_connected_hit_reduces_health();
        test_neighbor_cells_unlock_a_combo();
        test_guard_combo_triggers_interrupting_counter();
        test_pushboxes_prevent_fighter_body_overlap();
        test_eight_cells_end_the_round();
        test_seed_replays_the_same_outcome();
        test_invalid_fighter_stats_and_actions_are_rejected();
        test_advance_caps_catch_up_and_ignores_invalid_time();
        test_block_contact_freezes_fighter_state_for_hitstop();
        test_one_hundred_headless_rounds_complete_all_cells();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All procedural Potreby combat tests passed.\n";
    return 0;
}
