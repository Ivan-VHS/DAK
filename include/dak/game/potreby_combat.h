#ifndef DAK_GAME_POTREBY_COMBAT_H
#define DAK_GAME_POTREBY_COMBAT_H

#include <stdint.h>
#include "dak/game/engine.h"

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_COMBAT_ABI_MAJOR 1U
#define POTREBY_COMBAT_ABI_MINOR 0U
#define POTREBY_COMBAT_TICK_HZ 60U
#define POTREBY_ROUND_SECONDS 99U
#define POTREBY_ROUNDS_TO_WIN 2U
#define POTREBY_COMBO_WINDOW_TICKS 45U

typedef enum PotrebyStatus {
    POTREBY_OK = 0, POTREBY_INVALID_ARGUMENT, POTREBY_ABI_MISMATCH,
    POTREBY_WORLD_MISMATCH, POTREBY_STALE_ENTITY, POTREBY_TICK_ORDER,
    POTREBY_ROUND_OVER, POTREBY_MATCH_OVER
} PotrebyStatus;

typedef enum PotrebyArchetype {
    POTREBY_ACCELERATOR = 0, POTREBY_ZONER, POTREBY_COUNTER, POTREBY_BERSERK,
    POTREBY_TRICKSTER, POTREBY_TANK, POTREBY_STREET_BOXER, POTREBY_GRAPPLER,
    POTREBY_ARCHETYPE_COUNT
} PotrebyArchetype;

typedef enum PotrebyAction {
    POTREBY_NEUTRAL = 0, POTREBY_LIGHT = 1, POTREBY_HEAVY = 2,
    POTREBY_SPECIAL = 3, POTREBY_GUARD = 4
} PotrebyAction;

enum {
    POTREBY_P1_STARTED = 1U << 0, POTREBY_P2_STARTED = 1U << 1,
    POTREBY_P1_HIT = 1U << 2, POTREBY_P2_HIT = 1U << 3,
    POTREBY_P1_BLOCKED = 1U << 4, POTREBY_P2_BLOCKED = 1U << 5,
    POTREBY_ROUND_ENDED = 1U << 6, POTREBY_MATCH_ENDED = 1U << 7,
    POTREBY_P1_WHIFF = 1U << 8, POTREBY_P2_WHIFF = 1U << 9
};

typedef struct PotrebyMoveDefinition {
    uint16_t startup_ticks, recovery_ticks, stamina_cost, damage;
    int32_t range_q16;
} PotrebyMoveDefinition;

typedef struct PotrebyFighterDefinition {
    uint32_t id, archetype;
    const char *name, *role;
    uint16_t max_health, max_stamina;
    PotrebyMoveDefinition light, heavy, special;
} PotrebyFighterDefinition;

typedef struct PotrebyFighterState {
    DakGameEntity entity;
    uint32_t archetype;
    int32_t health, stamina;
    uint32_t pending_action, startup_left, recovery_left, hitstun_ticks;
    uint32_t combo_age_ticks, combo_hits, last_action;
    uint8_t repeat_count, guarding;
    uint16_t reserved;
} PotrebyFighterState;

typedef struct PotrebyMatch {
    uint32_t struct_size;
    uint16_t abi_major, abi_minor;
    uint32_t initialized, round_index, round_ticks_remaining;
    uint32_t rounds_p1, rounds_p2, round_over, match_over, winner, reserved;
    uint64_t world_generation, last_engine_tick;
    PotrebyFighterState player1, player2;
} PotrebyMatch;

typedef struct PotrebyInput { uint32_t action, reserved; } PotrebyInput;

typedef struct PotrebyStepReport {
    uint32_t struct_size, flags;
    uint64_t tick_index;
    uint32_t round_ticks_remaining, rounds_p1, rounds_p2, winner;
    int32_t p1_health, p2_health, p1_stamina, p2_stamina;
    uint32_t damage_to_p1, damage_to_p2;
} PotrebyStepReport;

const char *potreby_status_name(PotrebyStatus status);
uint32_t potreby_fighter_count(void);
const PotrebyFighterDefinition *potreby_fighter_at(uint32_t index);
const PotrebyFighterDefinition *potreby_fighter_by_id(uint32_t id);

PotrebyStatus potreby_match_init(
    PotrebyMatch *match, const DakGameWorld *world,
    DakGameEntity player1_entity, uint32_t player1_fighter_id,
    DakGameEntity player2_entity, uint32_t player2_fighter_id
);
PotrebyStatus potreby_match_step(
    PotrebyMatch *match, const DakGameWorld *world,
    PotrebyInput player1_input, PotrebyInput player2_input,
    PotrebyStepReport *report_out
);
PotrebyStatus potreby_match_next_round(PotrebyMatch *match);

#ifdef __cplusplus
}
#endif
#endif
