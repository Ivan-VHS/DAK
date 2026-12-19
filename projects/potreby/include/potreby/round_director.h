#ifndef POTREBY_ROUND_DIRECTOR_H
#define POTREBY_ROUND_DIRECTOR_H

#include <stddef.h>
#include <stdint.h>

#include "potreby/combat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_DIRECTOR_ABI_MAJOR 1U
#define POTREBY_DIRECTOR_ABI_MINOR 0U
#define POTREBY_DIRECTOR_SLOT_COUNT 8U
#define POTREBY_DIRECTOR_MIN_BEATS 3U
#define POTREBY_DIRECTOR_MAX_BEATS 8U
#define POTREBY_DIRECTOR_MAX_CANDIDATES 32U
#define POTREBY_DIRECTOR_MAX_TOTAL_WEIGHT UINT32_C(1000000)
#define POTREBY_DIRECTOR_RNG_RETRY_LIMIT 16U

typedef enum PotrebyDirectorStatus {
    POTREBY_DIRECTOR_OK = 0,
    POTREBY_DIRECTOR_INVALID_ARGUMENT,
    POTREBY_DIRECTOR_NOT_AI_CONTROLLED,
    POTREBY_DIRECTOR_PLAYER_INPUT_PENDING,
    POTREBY_DIRECTOR_ROUND_NOT_ACTIVE,
    POTREBY_DIRECTOR_EMPTY_CANDIDATES,
    POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE,
    POTREBY_DIRECTOR_WEIGHT_LIMIT,
    POTREBY_DIRECTOR_RETRY_LIMIT,
    POTREBY_DIRECTOR_PLAN_COMPLETE,
    POTREBY_DIRECTOR_BEAT_NOT_DUE,
    POTREBY_DIRECTOR_BEAT_SKIPPED,
    POTREBY_DIRECTOR_ACTOR_BUSY,
    POTREBY_DIRECTOR_INPUT_SUBMITTED,
    POTREBY_DIRECTOR_STALE_PLAN,
    POTREBY_DIRECTOR_INPUT_RELEASED
} PotrebyDirectorStatus;

typedef enum PotrebyDirectorAction {
    POTREBY_DIRECTOR_HAND = 0,
    POTREBY_DIRECTOR_LEG,
    POTREBY_DIRECTOR_GUARD,
    POTREBY_DIRECTOR_FOOTWORK,
    POTREBY_DIRECTOR_BREATH
} PotrebyDirectorAction;

typedef enum PotrebyDirectorMood {
    POTREBY_DIRECTOR_MOOD_BURST = 0,
    POTREBY_DIRECTOR_MOOD_DANCE,
    POTREBY_DIRECTOR_MOOD_GRIND,
    POTREBY_DIRECTOR_MOOD_FLURRY,
    POTREBY_DIRECTOR_MOOD_CLIMAX,
    POTREBY_DIRECTOR_MOOD_STALL,
    POTREBY_DIRECTOR_MOOD_DESPERATION,
    POTREBY_DIRECTOR_MOOD_MASTERY
} PotrebyDirectorMood;

typedef enum PotrebyDirectorRhythm {
    POTREBY_DIRECTOR_RHYTHM_STANDARD = 0,
    POTREBY_DIRECTOR_RHYTHM_SYNCOPATED,
    POTREBY_DIRECTOR_RHYTHM_RUBATO
} PotrebyDirectorRhythm;

typedef enum PotrebyDirectorTransition {
    POTREBY_DIRECTOR_TRANSITION_FLOW = 0,
    POTREBY_DIRECTOR_TRANSITION_COUNTER,
    POTREBY_DIRECTOR_TRANSITION_COMBO_FOLLOW,
    POTREBY_DIRECTOR_TRANSITION_RECENTER
} PotrebyDirectorTransition;

typedef enum PotrebyDirectorCandidateFlags {
    POTREBY_DIRECTOR_CANDIDATE_ENABLED = UINT8_C(1) << 0,
    POTREBY_DIRECTOR_CANDIDATE_LEGAL_NOW = UINT8_C(1) << 1,
    POTREBY_DIRECTOR_CANDIDATE_TELEGRAPH_READABLE = UINT8_C(1) << 2,
    POTREBY_DIRECTOR_CANDIDATE_COUNTERPLAY_AVAILABLE = UINT8_C(1) << 3,
    POTREBY_DIRECTOR_CANDIDATE_SAFE_NEUTRAL = UINT8_C(1) << 4,
    POTREBY_DIRECTOR_CANDIDATE_PERFECT_BLOCK = UINT8_C(1) << 5
} PotrebyDirectorCandidateFlags;

typedef struct PotrebyDirectorContext {
    uint64_t match_seed;
    uint64_t round_index;
    uint64_t arena_id;
    uint32_t actor_id;
    uint32_t opponent_id;
    uint32_t round_elapsed_ticks;
    uint16_t distance_px;
    uint16_t actor_health;
    uint16_t actor_max_health;
    uint16_t opponent_health;
    uint16_t opponent_max_health;
    uint16_t minimum_telegraph_frames;
    uint8_t actor_is_ai_controlled;
    uint8_t player_input_pending;
    uint8_t round_is_active;
    uint8_t opponent_is_guarding;
    uint8_t opponent_is_attacking;
    uint8_t perfect_blocks;
    uint8_t reserved[2];
} PotrebyDirectorContext;

typedef struct PotrebyDirectorCandidate {
    uint32_t candidate_id;
    uint32_t motif_id;
    uint16_t input_buttons;
    uint16_t base_weight;
    uint16_t startup_frames;
    uint16_t recovery_frames;
    uint16_t minimum_distance_px;
    uint16_t maximum_distance_px;
    uint8_t action;
    uint8_t flags;
    uint16_t reserved;
} PotrebyDirectorCandidate;

typedef struct PotrebyDirectorHistory {
    uint32_t recent_motif_ids[2];
} PotrebyDirectorHistory;

typedef struct PotrebyDirectorBeat {
    uint32_t candidate_id;
    uint32_t motif_id;
    uint32_t start_tick;
    uint32_t duration_ticks;
    uint16_t input_buttons;
    uint16_t blend_frames;
    uint16_t momentum_permille;
    uint8_t action;
    uint8_t slot_index;
    uint8_t accent;
    uint8_t transition;
} PotrebyDirectorBeat;

typedef struct PotrebyDirectorPlan {
    uint64_t digest;
    uint64_t match_seed;
    uint64_t round_index;
    uint64_t arena_id;
    uint32_t actor_id;
    uint32_t opponent_id;
    uint32_t start_round_frame;
    uint32_t derived_seed;
    uint32_t total_ticks;
    uint8_t beat_count;
    uint8_t slot_count;
    uint8_t mood;
    uint8_t rhythm;
    PotrebyDirectorBeat beats[POTREBY_DIRECTOR_MAX_BEATS];
} PotrebyDirectorPlan;


typedef struct PotrebyDirectorPlayback {
    uint64_t plan_digest;
    uint64_t next_sequence;
    uint16_t last_dispatched_buttons;
    uint8_t actor_index;
    uint8_t next_beat_index;
    uint8_t initialized;
    uint8_t reserved[3];
} PotrebyDirectorPlayback;

/*
 * Build a reproducible 3–8 beat cinematic phrase on an eight-slot rhythm grid.
 * Candidate data must come from the active fighter's authored move catalogue.
 * Only candidates already marked legal, readable and counterable are eligible.
 * Generation is pure. Optional playback submits only for an explicitly
 * AI-controlled actor after a fresh legality check; player inputs are untouched.
 */
PotrebyDirectorStatus potreby_round_director_generate(
    const PotrebyDirectorContext *context,
    const PotrebyDirectorCandidate *candidates,
    size_t candidate_count,
    const PotrebyDirectorHistory *history,
    PotrebyDirectorPlan *plan_out
);

/* Stable digest over the serialized plan fields; padding bytes are excluded. */
uint64_t potreby_round_director_plan_digest(const PotrebyDirectorPlan *plan);

/* Read authoritative round/fighter values from the live C17 match state. */
PotrebyDirectorStatus potreby_round_director_context_from_match(
    const PotrebyMatch *match,
    uint8_t actor_index,
    uint64_t arena_id,
    uint16_t minimum_telegraph_frames,
    uint8_t actor_is_ai_controlled,
    uint8_t player_input_pending,
    uint8_t perfect_blocks,
    PotrebyDirectorContext *context_out
);

/*
 * Initialize playback for one AI-owned fighter. Call playback_step before each
 * fixed simulation tick. It submits only a still-legal planned input and never
 * submits while player input is pending.
 */
PotrebyDirectorStatus potreby_round_director_playback_init(
    PotrebyDirectorPlayback *playback,
    const PotrebyDirectorPlan *plan,
    uint8_t actor_index,
    uint64_t first_input_sequence
);

PotrebyDirectorStatus potreby_round_director_playback_step(
    PotrebyDirectorPlayback *playback,
    const PotrebyDirectorPlan *plan,
    PotrebyMatch *match,
    uint64_t arena_id,
    uint16_t minimum_telegraph_frames,
    uint8_t actor_is_ai_controlled,
    uint8_t player_input_pending,
    uint8_t perfect_blocks,
    const PotrebyDirectorCandidate *candidates,
    size_t candidate_count
);

const char *potreby_round_director_status_name(PotrebyDirectorStatus status);
const char *potreby_round_director_mood_name(PotrebyDirectorMood mood);
const char *potreby_round_director_rhythm_name(PotrebyDirectorRhythm rhythm);

#ifdef __cplusplus
}
#endif

#endif
