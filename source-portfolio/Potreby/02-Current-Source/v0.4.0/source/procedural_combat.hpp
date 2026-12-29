#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace potreby {

inline constexpr std::size_t kCombatCellCount = 8;
inline constexpr int kProceduresPerCell = 15;
inline constexpr int kCombatTicksPerSecond = 60;

enum class CombatAction : std::uint8_t { Hand = 0, Foot = 1, Guard = 2 };
enum class LimbSide : std::uint8_t { Left = 0, Right = 1 };
inline LimbSide nextLimbSide(bool& next_right) noexcept
{
    const LimbSide side = next_right ? LimbSide::Right : LimbSide::Left;
    next_right = !next_right;
    return side;
}
enum class CombatMotion : std::uint8_t {
    Idle, Advancing, Running, Retreating, JumpStarting, Jumping, JumpLanding, Dashing,
    Crouching, Attacking, Guarding, Parrying, Falling, Hitstun, Recovering, Knockout
};
enum class CombatEventType : std::uint8_t {
    CellStarted, ProcedureStarted, ComboActivated, AttackStarted,
    HitConnected, AttackBlocked, CounterConnected, CellCompleted, RoundCompleted
};

struct FighterCombatDefinition {
    std::string name;
    int max_health = 1000;
    int hand_damage = 68;
    int foot_damage = 82;
    int movement_speed = 7;
    int guard_strength = 100;
};

struct FighterCombatState {
    std::string name;
    int health = 1000;
    int x = 0;
    int jump_height = 0;
    int jump_elapsed_ticks = 0;
    int jump_total_ticks = 0;
    int facing = 1;
    int stun_ticks = 0;
    int recovery_ticks = 0;
    int recovery_elapsed_ticks = 0;
    int recovery_total_ticks = 0;
    int attack_elapsed_ticks = -1;
    int attack_total_ticks = 1;
    CombatAction attack_action = CombatAction::Hand;
    LimbSide attack_side = LimbSide::Right;
    bool guarding = false;
    bool attacking = false;
    bool hit_applied = false;
    CombatMotion motion = CombatMotion::Idle;
};

struct CombatEvent {
    std::uint64_t sequence = 0;
    CombatEventType type = CombatEventType::ProcedureStarted;
    int cell = 0;
    int procedure = 0;
    int actor = -1;
    int damage = 0;
    std::string message;
};

struct ProceduralCombatConfig {
    FighterCombatDefinition player_one;
    FighterCombatDefinition player_two;
    int arena_width = 1280;
    int player_one_start_x = 360;
    int player_two_start_x = 920;
    int min_cell_seconds = 5;
    int max_cell_seconds = 15;
    std::uint32_t seed = 0x50545242u;
};

class ProceduralCombat {
public:
    using Plan = std::array<CombatAction, kCombatCellCount>;

    void start(const ProceduralCombatConfig& config,
               const Plan& player_one_plan,
               const Plan& player_two_plan);
    void advance(double elapsed_seconds);
    void step_ticks(std::size_t ticks);

    [[nodiscard]] bool active() const noexcept;
    [[nodiscard]] bool finished() const noexcept;
    [[nodiscard]] bool draw() const noexcept;
    [[nodiscard]] int winner() const noexcept;
    [[nodiscard]] int current_cell() const noexcept;
    [[nodiscard]] int current_procedure() const noexcept;
    [[nodiscard]] int current_cell_duration_ticks() const noexcept;
    [[nodiscard]] int current_cell_elapsed_ticks() const noexcept;
    [[nodiscard]] int hitstop_ticks() const noexcept;
    [[nodiscard]] int current_cell_duration_seconds() const noexcept;
    [[nodiscard]] int completed_cells() const noexcept;
    [[nodiscard]] int procedures_started(std::size_t cell) const noexcept;
    [[nodiscard]] const FighterCombatState& player_one() const noexcept;
    [[nodiscard]] const FighterCombatState& player_two() const noexcept;
    [[nodiscard]] const std::vector<CombatEvent>& events() const noexcept;
    [[nodiscard]] const CombatEvent* latest_event() const noexcept;
    [[nodiscard]] static const char* action_name(CombatAction action) noexcept;
    [[nodiscard]] static char action_code(CombatAction action) noexcept;

private:
    struct FighterRuntime {
        FighterCombatDefinition definition;
        FighterCombatState state;
        int cooldown_ticks = 0;
        int jump_remaining_ticks = 0;
        int jump_total_ticks = 0;
        int jump_apex = 0;
        int attack_startup_ticks = 0;
        int attack_active_ticks = 0;
        int attack_recovery_ticks = 0;
        int attack_damage = 0;
        int knockback = 0;
        int tactical_variant = 0;
        int combo_damage_percent = 100;
        int combo_counter_damage = 0;
        CombatAction attack_action = CombatAction::Hand;
        bool next_hand_right = true;
        bool next_foot_right = true;
        bool combo_active = false;
    };
    struct ComboInfo {
        const char* name = nullptr;
        int damage_percent = 100;
        int counter_damage = 0;
    };
    struct Rect { int left = 0; int right = 0; int bottom = 0; int top = 0; };
    struct Contact {
        int attacker = 0;
        int defender = 1;
        int damage = 0;
        bool blocked = false;
        bool counter = false;
    };

    ProceduralCombatConfig config_;
    std::array<Plan, 2> plans_{};
    std::array<FighterRuntime, 2> fighters_{};
    std::array<int, kCombatCellCount> cell_duration_ticks_{};
    std::array<int, kCombatCellCount> procedure_counts_{};
    std::vector<CombatEvent> events_;
    std::uint32_t random_state_ = 0x50545242u;
    std::uint64_t event_sequence_ = 0;
    std::size_t current_cell_ = 0;
    int current_procedure_ = -1;
    int cell_elapsed_ticks_ = 0;
    int total_ticks_ = 0;
    int hitstop_ticks_ = 0;
    double fractional_ticks_ = 0.0;
    bool active_ = false;
    bool finished_ = false;
    int winner_ = -1;

    [[nodiscard]] std::uint32_t random_u32() noexcept;
    [[nodiscard]] int random_between(int minimum, int maximum) noexcept;
    [[nodiscard]] static int clamp(int value, int minimum, int maximum) noexcept;
    [[nodiscard]] static int sign(int value) noexcept;
    [[nodiscard]] static int distance(const FighterCombatState& first,
                                      const FighterCombatState& second) noexcept;
    [[nodiscard]] static bool overlaps(const Rect& first, const Rect& second) noexcept;
    [[nodiscard]] Rect make_hurtbox(const FighterRuntime& fighter) const noexcept;
    [[nodiscard]] Rect make_hitbox(const FighterRuntime& fighter) const noexcept;
    [[nodiscard]] ComboInfo combo_for_cell(int player, std::size_t cell) const noexcept;

    void emit(CombatEventType type, int actor, int damage, std::string message);
    void begin_cell();
    void begin_procedure(int procedure);
    void step_fixed();
    void update_fighter(int index);
    void update_jump(FighterRuntime& fighter) noexcept;
    void move_toward(FighterRuntime& fighter, int direction, int extra_speed = 0) noexcept;
    void move_away(FighterRuntime& fighter, int direction, int extra_speed = 0) noexcept;
    void start_jump(FighterRuntime& fighter, int direction, bool retreat) noexcept;
    void start_attack(FighterRuntime& fighter, CombatAction action);
    void resolve_contacts();
    void apply_contact(const Contact& contact);
    void finish_round();
    void resolve_pushboxes() noexcept;
    void update_facing() noexcept;
};

} // namespace potreby
