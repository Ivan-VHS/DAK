#pragma once

#include <cstdint>
#include <string>

namespace potreby {

using Frame = std::uint32_t;
using Position = std::int32_t;

inline constexpr Frame kSimulationRate = 60;
inline constexpr Position kArenaWidth = 1000;
inline constexpr Position kMoveSpeedPerFrame = 12;

// Coordinates are abstract arena units. Rendering code may map them to pixels.
enum class FighterState {
    Neutral,
    Guarding,
    Startup,
    Active,
    Recovery,
    Hitstun,
    Blockstun,
    KnockedOut
};

struct InputFrame {
    bool move_left = false;
    bool move_right = false;
    bool attack = false;
    bool block = false;
};

struct MoveSpec {
    Frame startup_frames = 5;
    Frame active_frames = 2;
    Frame recovery_frames = 10;
    std::int32_t damage = 80;
    Frame hitstun_frames = 12;
    Frame blockstun_frames = 7;
    Position range = 180;
    Position pushback = 45;
};

struct FighterConfig {
    std::string name = "Fighter";
    Position start_position = 0;
    std::int32_t max_health = 1000;
};

struct FighterView {
    std::string name;
    std::int32_t health = 0;
    std::int32_t max_health = 0;
    Position position = 0;
    int facing = 1;
    FighterState state = FighterState::Neutral;
};

class CombatSimulation {
public:
    CombatSimulation(
        FighterConfig player_one = {"Player 1", 250, 1000},
        FighterConfig player_two = {"Player 2", 750, 1000},
        MoveSpec basic_attack = {}
    );

    // Advances the combat world by exactly one simulation frame.
    void step(const InputFrame& player_one_input, const InputFrame& player_two_input);

    [[nodiscard]] FighterView player_one() const;
    [[nodiscard]] FighterView player_two() const;
    [[nodiscard]] Frame current_frame() const noexcept;
    [[nodiscard]] bool round_over() const noexcept;

private:
    struct FighterRuntime {
        FighterConfig config;
        std::int32_t health = 1000;
        Position position = 0;
        int facing = 1;
        FighterState state = FighterState::Neutral;
        Frame state_frame = 0;
        bool has_hit_this_attack = false;
    };

    FighterRuntime player_one_;
    FighterRuntime player_two_;
    MoveSpec basic_attack_;
    Frame current_frame_ = 0;

    void process_input(FighterRuntime& fighter, const InputFrame& input);
    void advance_state(FighterRuntime& fighter);
    void update_facing();
    void resolve_attacks();
    void apply_contact(FighterRuntime& attacker, FighterRuntime& defender);
    [[nodiscard]] bool in_front_and_in_range(
        const FighterRuntime& attacker,
        const FighterRuntime& defender
    ) const noexcept;
    [[nodiscard]] FighterView make_view(const FighterRuntime& fighter) const;
};

[[nodiscard]] const char* to_string(FighterState state) noexcept;

} // namespace potreby
