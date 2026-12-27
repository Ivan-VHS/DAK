#include "potreby/combat_simulation.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace potreby {
namespace {

Position clamp_position(Position value) noexcept {
    return std::clamp(value, Position{0}, kArenaWidth);
}

} // namespace

CombatSimulation::CombatSimulation(
    FighterConfig player_one,
    FighterConfig player_two,
    MoveSpec basic_attack
)
    : player_one_{std::move(player_one)},
      player_two_{std::move(player_two)},
      basic_attack_(basic_attack) {
    if (player_one_.config.max_health <= 0 || player_two_.config.max_health <= 0) {
        throw std::invalid_argument("Fighter max_health must be positive");
    }
    if (basic_attack_.startup_frames == 0 || basic_attack_.active_frames == 0) {
        throw std::invalid_argument("Attack startup_frames and active_frames must be positive");
    }
    if (basic_attack_.damage < 0 || basic_attack_.range < 0 || basic_attack_.pushback < 0) {
        throw std::invalid_argument("Attack damage, range and pushback cannot be negative");
    }

    player_one_.health = player_one_.config.max_health;
    player_two_.health = player_two_.config.max_health;
    player_one_.position = clamp_position(player_one_.config.start_position);
    player_two_.position = clamp_position(player_two_.config.start_position);
    update_facing();
}

void CombatSimulation::step(
    const InputFrame& player_one_input,
    const InputFrame& player_two_input
) {
    if (round_over()) {
        return;
    }

    ++current_frame_;
    process_input(player_one_, player_one_input);
    process_input(player_two_, player_two_input);
    update_facing();
    advance_state(player_one_);
    advance_state(player_two_);
    resolve_attacks();
}

void CombatSimulation::process_input(FighterRuntime& fighter, const InputFrame& input) {
    if (fighter.state != FighterState::Neutral && fighter.state != FighterState::Guarding) {
        return;
    }

    if (input.block) {
        fighter.state = FighterState::Guarding;
        fighter.state_frame = 0;
        return;
    }

    if (input.attack) {
        fighter.state = FighterState::Startup;
        fighter.state_frame = 0;
        fighter.has_hit_this_attack = false;
        return;
    }

    fighter.state = FighterState::Neutral;
    const int horizontal = static_cast<int>(input.move_right) - static_cast<int>(input.move_left);
    fighter.position = clamp_position(
        fighter.position + static_cast<Position>(horizontal) * kMoveSpeedPerFrame
    );
}

void CombatSimulation::advance_state(FighterRuntime& fighter) {
    switch (fighter.state) {
    case FighterState::Startup:
        ++fighter.state_frame;
        if (fighter.state_frame >= basic_attack_.startup_frames) {
            fighter.state = FighterState::Active;
            fighter.state_frame = 0;
        }
        break;
    case FighterState::Active:
        ++fighter.state_frame;
        if (fighter.state_frame >= basic_attack_.active_frames) {
            fighter.state = FighterState::Recovery;
            fighter.state_frame = 0;
        }
        break;
    case FighterState::Recovery:
        ++fighter.state_frame;
        if (fighter.state_frame >= basic_attack_.recovery_frames) {
            fighter.state = FighterState::Neutral;
            fighter.state_frame = 0;
        }
        break;
    case FighterState::Hitstun:
        ++fighter.state_frame;
        if (fighter.state_frame >= basic_attack_.hitstun_frames) {
            fighter.state = FighterState::Neutral;
            fighter.state_frame = 0;
        }
        break;
    case FighterState::Blockstun:
        ++fighter.state_frame;
        if (fighter.state_frame >= basic_attack_.blockstun_frames) {
            fighter.state = FighterState::Neutral;
            fighter.state_frame = 0;
        }
        break;
    case FighterState::Neutral:
    case FighterState::Guarding:
    case FighterState::KnockedOut:
        break;
    }
}

void CombatSimulation::update_facing() {
    if (player_one_.position < player_two_.position) {
        player_one_.facing = 1;
        player_two_.facing = -1;
    } else if (player_one_.position > player_two_.position) {
        player_one_.facing = -1;
        player_two_.facing = 1;
    }
}

bool CombatSimulation::in_front_and_in_range(
    const FighterRuntime& attacker,
    const FighterRuntime& defender
) const noexcept {
    const std::int64_t delta = static_cast<std::int64_t>(defender.position) - attacker.position;
    const std::int64_t oriented_delta = delta * attacker.facing;
    return oriented_delta >= 0 && oriented_delta <= basic_attack_.range;
}

void CombatSimulation::resolve_attacks() {
    struct Contact {
        FighterRuntime* attacker;
        FighterRuntime* defender;
    };

    std::array<Contact, 2> contacts{};
    std::size_t contact_count = 0;

    const auto collect = [this, &contacts, &contact_count](FighterRuntime& attacker,
                                                           FighterRuntime& defender) {
        if (attacker.state == FighterState::Active && !attacker.has_hit_this_attack &&
            in_front_and_in_range(attacker, defender)) {
            attacker.has_hit_this_attack = true;
            contacts[contact_count++] = Contact{&attacker, &defender};
        }
    };

    collect(player_one_, player_two_);
    collect(player_two_, player_one_);

    // Collect both contacts before applying either one so simultaneous attacks can trade.
    for (std::size_t index = 0; index < contact_count; ++index) {
        apply_contact(*contacts[index].attacker, *contacts[index].defender);
    }
}

void CombatSimulation::apply_contact(FighterRuntime& attacker, FighterRuntime& defender) {
    if (defender.state == FighterState::Guarding) {
        defender.state = FighterState::Blockstun;
        defender.state_frame = 0;
    } else {
        defender.health = std::max(0, defender.health - basic_attack_.damage);
        defender.state = defender.health == 0 ? FighterState::KnockedOut : FighterState::Hitstun;
        defender.state_frame = 0;
    }

    defender.position = clamp_position(
        defender.position + static_cast<Position>(attacker.facing) * basic_attack_.pushback
    );
}

FighterView CombatSimulation::make_view(const FighterRuntime& fighter) const {
    return FighterView{
        fighter.config.name,
        fighter.health,
        fighter.config.max_health,
        fighter.position,
        fighter.facing,
        fighter.state
    };
}

FighterView CombatSimulation::player_one() const {
    return make_view(player_one_);
}

FighterView CombatSimulation::player_two() const {
    return make_view(player_two_);
}

Frame CombatSimulation::current_frame() const noexcept {
    return current_frame_;
}

bool CombatSimulation::round_over() const noexcept {
    return player_one_.health == 0 || player_two_.health == 0;
}

const char* to_string(FighterState state) noexcept {
    switch (state) {
    case FighterState::Neutral: return "Neutral";
    case FighterState::Guarding: return "Guarding";
    case FighterState::Startup: return "Startup";
    case FighterState::Active: return "Active";
    case FighterState::Recovery: return "Recovery";
    case FighterState::Hitstun: return "Hitstun";
    case FighterState::Blockstun: return "Blockstun";
    case FighterState::KnockedOut: return "KnockedOut";
    }
    return "Unknown";
}

} // namespace potreby
