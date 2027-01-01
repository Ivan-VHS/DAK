#ifndef DAK_RIFT_WARDEN_H
#define DAK_RIFT_WARDEN_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_RIFT_WARDEN_ABI_VERSION 1U
#define DAK_RIFT_WARDEN_TICK_HZ 60U
#define DAK_RIFT_WARDEN_Q16_ONE INT32_C(65536)
#define DAK_RIFT_WARDEN_PLAYER_HP_MAX 1000U
#define DAK_RIFT_WARDEN_BOSS_HP_MAX 1200U
#define DAK_RIFT_WARDEN_ARENA_RADIUS_Q16 (INT32_C(64) * DAK_RIFT_WARDEN_Q16_ONE)
typedef enum DakRiftWardenPressed {
 DAK_RIFT_WARDEN_LIGHT_ATTACK = UINT32_C(1) << 0,
 DAK_RIFT_WARDEN_HEAVY_ATTACK = UINT32_C(1) << 1,
 DAK_RIFT_WARDEN_DODGE = UINT32_C(1) << 2,
 DAK_RIFT_WARDEN_PARRY = UINT32_C(1) << 3
} DakRiftWardenPressed;
typedef enum DakRiftWardenHeld { DAK_RIFT_WARDEN_BLOCK = UINT32_C(1) << 0 } DakRiftWardenHeld;
typedef enum DakRiftWardenWeapon {
 DAK_RIFT_WARDEN_SWORD = 1, DAK_RIFT_WARDEN_AXE = 2,
 DAK_RIFT_WARDEN_MACE = 3, DAK_RIFT_WARDEN_SPEAR = 4
} DakRiftWardenWeapon;
typedef enum DakRiftWardenBossStage {
 DAK_RIFT_WARDEN_GATEKEEPER = 0, DAK_RIFT_WARDEN_ASHEN_KNIGHT = 1,
 DAK_RIFT_WARDEN_RIFTBOUND = 2
} DakRiftWardenBossStage;
typedef enum DakRiftWardenBossAttack {
 DAK_RIFT_WARDEN_ATTACK_NONE = 0, DAK_RIFT_WARDEN_ATTACK_SLASH = 1,
 DAK_RIFT_WARDEN_ATTACK_OVERHEAD = 2, DAK_RIFT_WARDEN_ATTACK_THRUST = 3,
 DAK_RIFT_WARDEN_ATTACK_SWEEP = 4
} DakRiftWardenBossAttack;
typedef enum DakRiftWardenPlayerAttack {
 DAK_RIFT_WARDEN_PLAYER_ATTACK_NONE = 0, DAK_RIFT_WARDEN_PLAYER_ATTACK_LIGHT = 1,
 DAK_RIFT_WARDEN_PLAYER_ATTACK_HEAVY = 2
} DakRiftWardenPlayerAttack;
typedef enum DakRiftWardenAttackPhase {
 DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE = 0, DAK_RIFT_WARDEN_ATTACK_PHASE_WINDUP = 1,
 DAK_RIFT_WARDEN_ATTACK_PHASE_ACTIVE = 2, DAK_RIFT_WARDEN_ATTACK_PHASE_RECOVERY = 3
} DakRiftWardenAttackPhase;
typedef enum DakRiftWardenOutcome {
 DAK_RIFT_WARDEN_RUNNING = 0, DAK_RIFT_WARDEN_WON = 1, DAK_RIFT_WARDEN_LOST = 2
} DakRiftWardenOutcome;
typedef enum DakRiftWardenResult {
 DAK_RIFT_WARDEN_OK = 0, DAK_RIFT_WARDEN_INVALID_ARGUMENT = 1,
 DAK_RIFT_WARDEN_ABI_MISMATCH = 2, DAK_RIFT_WARDEN_GAME_OVER = 3,
 DAK_RIFT_WARDEN_BUSY = 4, DAK_RIFT_WARDEN_NUMERIC_OVERFLOW = 5
} DakRiftWardenResult;
typedef struct DakRiftWardenInput {
 uint32_t pressed;
 uint32_t held;
 int16_t move_x; /* -1000..1000 */
 int16_t move_y; /* -1000..1000 */
 uint32_t dt_ticks; /* exactly one; the host owns frame-time accumulation */
 uint32_t reserved;
} DakRiftWardenInput;
typedef struct DakRiftWardenState {
 uint32_t struct_size, abi_version, outcome, weapon;
 uint32_t boss_stage, boss_attack_kind, boss_telegraph_ticks, boss_attack_active_ticks;
 uint32_t boss_attack_resolved, boss_vulnerable_ticks, boss_stagger_ticks, boss_cooldown_ticks;
 uint32_t player_attack_kind, player_attack_phase, player_attack_ticks, player_attack_hit;
 uint32_t dodge_ticks, dodge_cooldown, stamina_regen_delay, guard_break_ticks;
 uint32_t player_hp, player_stamina, boss_hp, boss_posture;
 uint32_t landed_hits, parry_count, dodge_count, combo;
 int32_t player_x_q16, player_y_q16, player_facing_x_q16, player_facing_y_q16;
 int32_t boss_x_q16, boss_y_q16, boss_facing_x_q16, boss_facing_y_q16;
 uint64_t seed, tick_index, last_hit_tick;
} DakRiftWardenState;
const char *dak_rift_warden_result_name(DakRiftWardenResult result);
DakRiftWardenResult dak_rift_warden_state_init(DakRiftWardenState *state, DakRiftWardenWeapon weapon, uint64_t seed);
DakRiftWardenResult dak_rift_warden_set_weapon(DakRiftWardenState *state, DakRiftWardenWeapon weapon);
DakRiftWardenResult dak_rift_warden_step(DakRiftWardenState *state, const DakRiftWardenInput *input);
DakRiftWardenResult dak_rift_warden_state_digest(const DakRiftWardenState *state, uint64_t *digest_out);
#ifdef __cplusplus
}
#endif
#endif
