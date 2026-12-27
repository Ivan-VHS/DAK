#include "potreby/combat_simulation.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace potreby {
namespace {

Position clamp_position(Position value) noexcept {
    return std::clamp(value, Position{0}, kArenaWidth);
}

std::uint64_t hash_byte(std::uint64_t hash, std::uint8_t value) noexcept {
    return (hash ^ value) * 1099511628211ULL;
}

template <typename T>
std::uint64_t hash_integer(std::uint64_t hash, T value) noexcept {
    using Unsigned = std::make_unsigned_t<T>;
    Unsigned bits = static_cast<Unsigned>(value);
    for (std::size_t index = 0; index < sizeof(T); ++index) {
        hash = hash_byte(hash, static_cast<std::uint8_t>(bits & 0xffU));
        bits >>= 8U;
    }
    return hash;
}

bool valid_move(const MoveSpec& move) noexcept {
    return move.startup_frames > 0 && move.active_frames > 0 &&
           move.recovery_frames > 0 && move.hitstun_frames > 0 &&
           move.blockstun_frames > 0 && move.damage >= 0 &&
           move.range > Position{0} && move.pushback >= Position{ 0} &&
           move.hitbox.width > Position{0} && move.hitbox.height > Position{0} &&
           move.hitbox.forward_offset >= Position{0} &&
           move.hitbox.active_offset_frames < move.active_frames;
}

} // namespace

std::vector<std::string> validate_moveset(const Moveset& moveset) {
    std::vector<std::string> errors;
    if (moveset.schema_version != 1U) {
        errors.emplace_back("unsupported moveset schema_version (expected 1)");
    }
    if (moveset.moves.empty()) {
        errors.emplace_back("moveset must contain at least one move");
        return errors;
    }

    for (std::size_t index = 0; index < moveset.moves.size(); ++index) {
        const auto& definition = moveset.moves[index];
        const std::string prefix = "moves[" + std::to_string(index) + "]: ";
        if (definition.id.empty()) {
            errors.emplace_back(prefix + "id must not be empty");
        }
        if (!valid_move(definition.move)) {
            errors.emplace_back(prefix + "timing, damage, pushback or hitbox bounds are invalid");
        }
        for (std::size_t previous = 0; previous < index; ++previous) {
            if (moveset.moves[previous].id == definition.id) {
                errors.emplace_back(prefix + "duplicate move id '" + definition.id + "'");
                break;
            }
        }
    }
    return errors;
}

bool overlaps(const Aabb& lhs, const Aabb& rhs) noexcept {
    if (lhs.width <= Position{0} || lhs.height <= Position{0} ||
        rhs.width <= Position{0} || rhs.height <= Position{ 0}) {
        return false;
    }
    const Position lhs_right = lhs.left + lhs.width;
    const Position rhs_right = rhs.left + rhs.width;
    const Position lhs_top = lhs.bottom + lhs.height;
    const Position rhs_top = rhs.bottom + rhs.height;
    return lhs.left < rhs_right && rhs.left < lhs_right &&
           lhs.bottom < rhs_top && rhs.bottom < lhs_top;
}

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
    if (player_one_.config.hurtbox.width <= Position{0} ||
        player_one_.config.hurtbox.height <= Position{0} ||
        player_two_.config.hurtbox.width <= Position{0} ||
        player_two_.config.hurtbox.height <= Position{0}) {
        throw std::invalid_argument("Fighter hurtbox dimensions must be positive");
    }
    if (!valid_move(basic_attack_)) {
        throw std::invalid_argument("Basic attack contains invalid frame data or hitbox bounds");
    }

    player_one_.health = player_one_.config.max_health;
    player_two_.health = player_two_.config.max_health;
    player_one_.position = clamp_position(player_one_.config.start_position);
    player_two_.position = clamp_position(player_two_.config.start_position);
    update_facing();
    resolve_pushboxes();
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
    if (hitstop_remaining_ > 0) {
        --hitstop_remaining_;
        return;
    }

    process_input(player_one_, normalize_input(player_one_input));
    process_input(player_two_, normalize_input(player_two_input));
    update_facing();
    advance_state(player_one_);
    advance_state(player_two_);
    resolve_pushboxes();
    update_facing();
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
    const int horizontal = static_cast<int>(input.move_right) -
                           static_cast<int>(input.move_left);
    fighter.position = clamp_position(
        fighter.position + kMoveSpeedPerFrame * horizontal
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

void CombatSimulation::update_facing() noexcept {
    if (player_one_.position < player_two_.position) {
        player_one_.facing = 1;
        player_two_.facing = -1;
    } else if (player_one_.position > player_two_.position) {
        player_one_.facing = -1;
        player_two_.facing = 1;
    }
}

void CombatSimulation::resolve_pushboxes() noexcept {
    const Position required_distance =
        (player_one_.config.hurtbox.width + player_two_.config.hurtbox.width) / 2;
    const Position delta = player_two_.position - player_one_.position;
    const Position distance = delta < Position{0} ? -delta : delta;
    if (distance >= required_distance) {
        return;
    }

    const Position overlap = required_distance - distance;
    const Position first_share = overlap / 2;
    const Position second_share = overlap - first_share;
    if (player_one_.position <= player_two_.position) {
        player_one_.position = clamp_position(player_one_.position - first_share);
        player_two_.position = clamp_position(player_two_.position + second_share);
    } else {
        player_one_.position = clamp_position(player_one_.position + first_share);
        player_two_.position = clamp_position(player_two_.position - second_share);
    }
}

Aabb CombatSimulation::make_hurtbox(const FighterRuntime& fighter) const noexcept {
    const Position half_width = fighter.config.hurtbox.width / 2;
    return Aabb{
        fighter.position - half_width,
        Position{0},
        fighter.config.hurtbox.width,
        fighter.config.hurtbox.height
    };
}

Aabb CombatSimulation::make_hitbox(const FighterRuntime& fighter) const noexcept {
    const Position forward = basic_attack_.hitbox.forward_offset;
    const Position left = fighter.facing >= 0
        ? fighter.position + forward
        : fighter.position - forward - std::min(basic_attack_.range, basic_attack_.hitbox.width);
    return Aabb{
        left,
        basic_attack_.hitbox.vertical_offset,
        std::min(basic_attack_.range, basic_attack_.hitbox.width),
        basic_attack_.hitbox.height
    };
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
        if (attacker.state != FighterState::Active || attacker.has_hit_this_attack ||
            attacker.state_frame <= basic_attack_.hitbox.active_offset_frames) {
            return;
        }
        const Aabb hitbox = make_hitbox(attacker);
        const Aabb hurtbox = make_hurtbox(defender);
        if (overlaps(hitbox, hurtbox)) {
            attacker.has_hit_this_attack = true;
            contacts[contact_count++] = Contact{&attacker, &defender};
        }
    };

    collect(player_one_, player_two_);
    collect(player_two_, player_one_);

    // Gather contacts before applying them: simultaneous attacks can trade.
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
        defender.position + basic_attack_.pushback * attacker.facing
    );
    hitstop_remaining_ = std::max(hitstop_remaining_, basic_attack_.hitstop_frames);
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

FighterView CombatSimulation::player_one() const { return make_view(player_one_); }
FighterView CombatSimulation::player_two() const { return make_view(player_two_); }
Frame CombatSimulation::current_frame() const noexcept { return current_frame_; }
Frame CombatSimulation::hitstop_remaining() const noexcept { return hitstop_remaining_; }

bool CombatSimulation::round_over() const noexcept {
    return player_one_.health == 0 || player_two_.health == 0;
}


FrameSnapshot CombatSimulation::save_state() const {
    const auto capture = [](const FighterRuntime& fighter) {
        return CombatFighterSnapshot{
            fighter.config,
            fighter.health,
            fighter.position,
            fighter.facing,
            fighter.state,
            fighter.state_frame,
            fighter.has_hit_this_attack
        };
    };

    return FrameSnapshot{
        1U,
        capture(player_one_),
        capture(player_two_),
        basic_attack_,
        current_frame_,
        hitstop_remaining_
    };
}

void CombatSimulation::load_state(const FrameSnapshot& snapshot) {
    const auto valid_fighter = [&snapshot](const CombatFighterSnapshot& fighter) {
        if (fighter.config.max_health <= 0 || fighter.health < 0 ||
            fighter.health > fighter.config.max_health ||
            fighter.config.hurtbox.width <= Position{0} ||
            fighter.config.hurtbox.height <= Position{0} ||
            fighter.position < Position{0} || fighter.position > kArenaWidth ||
            (fighter.facing != -1 && fighter.facing != 1)) {
            return false;
        }

        const auto state_value = static_cast<std::uint8_t>(fighter.state);
        if (state_value > static_cast<std::uint8_t>(FighterState::KnockedOut)) {
            return false;
        }
        if ((fighter.health == 0) != (fighter.state == FighterState::KnockedOut)) {
            return false;
        }

        switch (fighter.state) {
        case FighterState::Startup:
            return fighter.state_frame < snapshot.basic_attack.startup_frames;
        case FighterState::Active:
            return fighter.state_frame < snapshot.basic_attack.active_frames;
        case FighterState::Recovery:
            return fighter.state_frame < snapshot.basic_attack.recovery_frames;
        case FighterState::Hitstun:
            return fighter.state_frame < snapshot.basic_attack.hitstun_frames;
        case FighterState::Blockstun:
            return fighter.state_frame < snapshot.basic_attack.blockstun_frames;
        case FighterState::Neutral:
        case FighterState::Guarding:
        case FighterState::KnockedOut:
            return fighter.state_frame == 0;
        }
        return false;
    };

    const Moveset move_check{1U, {{"snapshot_move", snapshot.basic_attack}}};
    if (snapshot.schema_version != 1U ||
        snapshot.hitstop_remaining > snapshot.basic_attack.hitstop_frames ||
        !validate_moveset(move_check).empty() ||
        !valid_fighter(snapshot.player_one) ||
        !valid_fighter(snapshot.player_two)) {
        throw std::invalid_argument("frame snapshot is incompatible or contains invalid state");
    }

    const auto restore = [](const CombatFighterSnapshot& source) {
        FighterRuntime fighter{};
        fighter.config = source.config;
        fighter.health = source.health;
        fighter.position = source.position;
        fighter.facing = source.facing;
        fighter.state = source.state;
        fighter.state_frame = source.state_frame;
        fighter.has_hit_this_attack = source.has_hit_this_attack;
        return fighter;
    };

    FighterRuntime player_one = restore(snapshot.player_one);
    FighterRuntime player_two = restore(snapshot.player_two);

    player_one_ = std::move(player_one);
    player_two_ = std::move(player_two);
    basic_attack_ = snapshot.basic_attack;
    current_frame_ = snapshot.current_frame;
    hitstop_remaining_ = snapshot.hitstop_remaining;
}

std::uint64_t CombatSimulation::state_hash() const noexcept {
    std::uint64_t hash = 14695981039346656037ULL;
    hash = hash_integer(hash, current_frame_);
    hash = hash_integer(hash, hitstop_remaining_);
    hash = hash_integer(hash, player_one_.config.max_health);
    hash = hash_integer(hash, player_two_.config.max_health);
    hash = hash_integer(hash, player_one_.config.hurtbox.width.raw());
    hash = hash_integer(hash, player_one_.config.hurtbox.height.raw());
    hash = hash_integer(hash, player_two_.config.hurtbox.width.raw());
    hash = hash_integer(hash, player_two_.config.hurtbox.height.raw());
    hash = hash_integer(hash, basic_attack_.startup_frames);
    hash = hash_integer(hash, basic_attack_.active_frames);
    hash = hash_integer(hash, basic_attack_.recovery_frames);
    hash = hash_integer(hash, basic_attack_.damage);
    hash = hash_integer(hash, basic_attack_.hitstun_frames);
    hash = hash_integer(hash, basic_attack_.blockstun_frames);
    hash = hash_integer(hash, basic_attack_.range.raw());
    hash = hash_integer(hash, basic_attack_.pushback.raw());
    hash = hash_integer(hash, basic_attack_.hitstop_frames);
    hash = hash_integer(hash, basic_attack_.hitbox.forward_offset.raw());
    hash = hash_integer(hash, basic_attack_.hitbox.vertical_offset.raw());
    hash = hash_integer(hash, basic_attack_.hitbox.width.raw());
    hash = hash_integer(hash, basic_attack_.hitbox.height.raw());
    hash = hash_integer(hash, basic_attack_.hitbox.active_offset_frames);
    const auto add_fighter = [&hash](const FighterRuntime& fighter) {
        hash = hash_integer(hash, fighter.health);
        hash = hash_integer(hash, fighter.position.raw());
        hash = hash_integer(hash, static_cast<std::uint8_t>(fighter.facing));
        hash = hash_integer(hash, static_cast<std::uint8_t>(fighter.state));
        hash = hash_integer(hash, fighter.state_frame);
        hash = hash_integer(hash, static_cast<std::uint8_t>(fighter.has_hit_this_attack));
    };
    add_fighter(player_one_);
    add_fighter(player_two_);
    return hash;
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