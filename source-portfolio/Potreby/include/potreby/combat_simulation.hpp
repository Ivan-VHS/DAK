#pragma once

#include "potreby/fixed.hpp"
#include "potreby/runtime.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace potreby {

using Frame = Tick;
using Position = Fixed;

inline constexpr Frame kSimulationRate = kSimulationRateHz;
inline constexpr Position kArenaWidth = Position{1000};
inline constexpr Position kMoveSpeedPerFrame = Position{12};

enum class FighterState : std::uint8_t {
    Neutral,
    Guarding,
    Startup,
    Active,
    Recovery,
    Hitstun,
    Blockstun,
    KnockedOut
};

struct Aabb {
    Position left{};
    Position bottom{};
    Position width{};
    Position height{};
};

struct HitboxSpec {
    Position forward_offset{};
    Position vertical_offset{};
    Position width{180};
    Position height{120};
    Frame active_offset_frames = 0;
};

struct HurtboxSpec {
    Position width{60};
    Position height{160};
};

struct MoveSpec {
    Frame startup_frames = 5;
    Frame active_frames = 2;
    Frame recovery_frames = 10;
    std::int32_t damage = 80;
    Frame hitstun_frames = 12;
    Frame blockstun_frames = 7;
    Position range{180};
    Position pushback{45};
    Frame hitstop_frames = 4;
    HitboxSpec hitbox{};
};

struct MoveDefinition {
    std::string id;
    MoveSpec move{};
};

struct Moveset {
    std::uint32_t schema_version = 1;
    std::vector<MoveDefinition> moves;
};

[[nodiscard]] std::vector<std::string> validate_moveset(const Moveset& moveset);
[[nodiscard]] bool overlaps(const Aabb& lhs, const Aabb& rhs) noexcept;

struct FighterConfig {
    std::string name = "Fighter";
    Position start_position{};
    std::int32_t max_health = 1000;
    HurtboxSpec hurtbox{};
};

struct FighterView {
    std::string name;
    std::int32_t health = 0;
    std::int32_t max_health = 0;
    Position position{};
    int facing = 1;
    FighterState state = FighterState::Neutral;
};

// Copyable snapshot of all authoritative combat state.
// It is suitable for deterministic replay checkpoints and rollback experiments.
struct CombatFighterSnapshot {
    FighterConfig config;
    std::int32_t health = 1000;
    Position position{};
    int facing = 1;
    FighterState state = FighterState::Neutral;
    Frame state_frame = 0;
    bool has_hit_this_attack = false;
};

struct FrameSnapshot {
    std::uint32_t schema_version = 1;
    CombatFighterSnapshot player_one;
    CombatFighterSnapshot player_two;
    MoveSpec basic_attack{};
    Frame current_frame = 0;
    Frame hitstop_remaining = 0;
};

class CombatSimulation {
public:
    CombatSimulation(
        FighterConfig player_one = {"Player 1", Position{250}, 1000, {}},
        FighterConfig player_two = {"Player 2", Position{750}, 1000, {}},
        MoveSpec basic_attack = {}
    );

    // Advances exactly one authoritative simulation tick.
    void step(const InputFrame& player_one_input, const InputFrame& player_two_input);

    [[nodiscard]] FighterView player_one() const;
    [[nodiscard]] FighterView player_two() const;
    [[nodiscard]] Frame current_frame() const noexcept;
    [[nodiscard]] bool round_over() const noexcept;
    [[nodiscard]] Frame hitstop_remaining() const noexcept;
    [[nodiscard]] std::uint64_t state_hash() const noexcept;
    [[nodiscard]] FrameSnapshot save_state() const;
    void load_state(const FrameSnapshot& snapshot);

private:
    struct FighterRuntime {
        FighterConfig config;
        std::int32_t health = 1000;
        Position position{};
        int facing = 1;
        FighterState state = FighterState::Neutral;
        Frame state_frame = 0;
        bool has_hit_this_attack = false;
    };

    FighterRuntime player_one_;
    FighterRuntime player_two_;
    MoveSpec basic_attack_;
    Frame current_frame_ = 0;
    Frame hitstop_remaining_ = 0;

    void process_input(FighterRuntime& fighter, const InputFrame& input);
    void advance_state(FighterRuntime& fighter);
    void update_facing() noexcept;
    void resolve_pushboxes() noexcept;
    void resolve_attacks();
    void apply_contact(FighterRuntime& attacker, FighterRuntime& defender);
    [[nodiscard]] Aabb make_hurtbox(const FighterRuntime& fighter) const noexcept;
    [[nodiscard]] Aabb make_hitbox(const FighterRuntime& fighter) const noexcept;
    [[nodiscard]] FighterView make_view(const FighterRuntime& fighter) const;
};

[[nodiscard]] const char* to_string(FighterState state) noexcept;

} // namespace potreby
