#include "potreby/round_director.h"

#include <limits.h>
#include <string.h>

#define DIRECTOR_KNOWN_BUTTONS ((uint16_t)(POTREBY_BUTTON_LEFT | POTREBY_BUTTON_RIGHT | \
    POTREBY_BUTTON_LIGHT | POTREBY_BUTTON_HEAVY | POTREBY_BUTTON_SPECIAL | POTREBY_BUTTON_GUARD))
#define DIRECTOR_ATTACK_BUTTONS ((uint16_t)(POTREBY_BUTTON_LIGHT | POTREBY_BUTTON_HEAVY | POTREBY_BUTTON_SPECIAL))
#define DIRECTOR_DIRECTION_BUTTONS ((uint16_t)(POTREBY_BUTTON_LEFT | POTREBY_BUTTON_RIGHT))
#define DIRECTOR_KNOWN_FLAGS ((uint8_t)(POTREBY_DIRECTOR_CANDIDATE_ENABLED | \
    POTREBY_DIRECTOR_CANDIDATE_LEGAL_NOW | POTREBY_DIRECTOR_CANDIDATE_TELEGRAPH_READABLE | \
    POTREBY_DIRECTOR_CANDIDATE_COUNTERPLAY_AVAILABLE | POTREBY_DIRECTOR_CANDIDATE_SAFE_NEUTRAL | \
    POTREBY_DIRECTOR_CANDIDATE_PERFECT_BLOCK))
#define DIRECTOR_MAX_FRAME_VALUE UINT16_C(600)

static const uint8_t standard_ticks[POTREBY_DIRECTOR_SLOT_COUNT] = {
    15U, 15U, 15U, 15U, 15U, 15U, 15U, 15U
};

static const uint8_t syncopated_ticks[POTREBY_DIRECTOR_SLOT_COUNT] = {
    11U, 19U, 11U, 19U, 7U, 12U, 8U, 13U
};

static const uint8_t rubato_ticks[POTREBY_DIRECTOR_SLOT_COUNT] = {
    20U, 18U, 16U, 14U, 12U, 10U, 8U, 6U
};

typedef struct DirectorRng {
    uint32_t state;
} DirectorRng;

typedef struct DirectorPoolEntry {
    size_t candidate_index;
    uint32_t weight;
} DirectorPoolEntry;

static const uint8_t *rhythm_ticks(uint8_t rhythm);

static uint64_t hash_byte(uint64_t hash, uint8_t value) {
    return (hash ^ (uint64_t)value) * UINT64_C(1099511628211);
}

static uint64_t hash_u32(uint64_t hash, uint32_t value) {
    for (uint32_t shift = 0U; shift < 32U; shift += 8U) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

static uint64_t hash_u64(uint64_t hash, uint64_t value) {
    for (uint32_t shift = 0U; shift < 64U; shift += 8U) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

static uint32_t derive_round_seed(const PotrebyDirectorContext *context) {
    uint64_t hash = UINT64_C(14695981039346656037);
    hash = hash_u64(hash, context->match_seed);
    hash = hash_u64(hash, context->round_index);
    hash = hash_u64(hash, context->arena_id);
    hash = hash_u32(hash, context->actor_id);
    hash = hash_u32(hash, context->opponent_id);
    return (uint32_t)(hash % UINT64_C(2147483646)) + 1U;
}

static void rng_seed(DirectorRng *rng, uint32_t seed) {
    rng->state = seed == 0U ? 1U : ((seed - 1U) % UINT32_C(2147483646)) + 1U;
}

static uint32_t rng_next(DirectorRng *rng) {
    const uint64_t next = (uint64_t)rng->state * UINT64_C(48271) % UINT64_C(2147483647);
    rng->state = (uint32_t)next;
    return rng->state - 1U;
}

static PotrebyDirectorStatus rng_bounded(DirectorRng *rng, uint32_t upper_bound, uint32_t *value_out) {
    const uint32_t range = UINT32_C(2147483646);
    uint32_t limit;
    if (rng == NULL || value_out == NULL || upper_bound == 0U ||
        upper_bound > POTREBY_DIRECTOR_MAX_TOTAL_WEIGHT) {
        return POTREBY_DIRECTOR_INVALID_ARGUMENT;
    }
    limit = range - (range % upper_bound);
    for (uint32_t attempt = 0U; attempt < POTREBY_DIRECTOR_RNG_RETRY_LIMIT; ++attempt) {
        const uint32_t value = rng_next(rng);
        if (value < limit) {
            *value_out = value % upper_bound;
            return POTREBY_DIRECTOR_OK;
        }
    }
    return POTREBY_DIRECTOR_RETRY_LIMIT;
}

static int is_attack(uint8_t action) {
    return action == (uint8_t)POTREBY_DIRECTOR_HAND || action == (uint8_t)POTREBY_DIRECTOR_LEG;
}

static int action_valid(const PotrebyDirectorCandidate *candidate) {
    const uint16_t buttons = candidate->input_buttons;
    const uint16_t attacks = (uint16_t)(buttons & DIRECTOR_ATTACK_BUTTONS);
    const uint16_t directions = (uint16_t)(buttons & DIRECTOR_DIRECTION_BUTTONS);
    if (candidate->action > (uint8_t)POTREBY_DIRECTOR_BREATH ||
        (buttons & (uint16_t)~DIRECTOR_KNOWN_BUTTONS) != 0U) {
        return 0;
    }
    switch ((PotrebyDirectorAction)candidate->action) {
        case POTREBY_DIRECTOR_HAND:
        case POTREBY_DIRECTOR_LEG:
            return attacks != 0U && (attacks & (uint16_t)(attacks - 1U)) == 0U &&
                   directions == 0U && (buttons & (uint16_t)POTREBY_BUTTON_GUARD) == 0U;
        case POTREBY_DIRECTOR_GUARD:
            return (buttons & (uint16_t)POTREBY_BUTTON_GUARD) != 0U && attacks == 0U && directions == 0U;
        case POTREBY_DIRECTOR_FOOTWORK:
            return (directions == (uint16_t)POTREBY_BUTTON_LEFT ||
                    directions == (uint16_t)POTREBY_BUTTON_RIGHT) && attacks == 0U &&
                   (buttons & (uint16_t)POTREBY_BUTTON_GUARD) == 0U;
        case POTREBY_DIRECTOR_BREATH:
            return buttons == 0U;
        default:
            return 0;
    }
}

static int candidate_valid(const PotrebyDirectorContext *context,
                           const PotrebyDirectorCandidate *candidate) {
    const uint8_t required = (uint8_t)(POTREBY_DIRECTOR_CANDIDATE_ENABLED |
        POTREBY_DIRECTOR_CANDIDATE_LEGAL_NOW);
    if (candidate->candidate_id == 0U || candidate->motif_id == 0U ||
        candidate->base_weight == 0U || candidate->reserved != 0U ||
        (candidate->flags & (uint8_t)~DIRECTOR_KNOWN_FLAGS) != 0U ||
        (candidate->flags & required) != required || !action_valid(candidate)) {
        return 0;
    }
    if (candidate->minimum_distance_px > candidate->maximum_distance_px ||
        context->distance_px < candidate->minimum_distance_px ||
        context->distance_px > candidate->maximum_distance_px) {
        return 0;
    }
    if (is_attack(candidate->action)) {
        const uint8_t attack_requirements = (uint8_t)(POTREBY_DIRECTOR_CANDIDATE_TELEGRAPH_READABLE |
            POTREBY_DIRECTOR_CANDIDATE_COUNTERPLAY_AVAILABLE);
        if ((candidate->flags & attack_requirements) != attack_requirements ||
            candidate->startup_frames < context->minimum_telegraph_frames ||
            candidate->startup_frames == 0U || candidate->recovery_frames == 0U ||
            candidate->startup_frames > DIRECTOR_MAX_FRAME_VALUE ||
            candidate->recovery_frames > DIRECTOR_MAX_FRAME_VALUE) {
            return 0;
        }
    }
    return 1;
}

static uint32_t candidate_weight(const PotrebyDirectorCandidate *candidate,
                                 const PotrebyDirectorContext *context,
                                 uint8_t slot_index,
                                 int previous_action) {
    uint32_t weight = (uint32_t)candidate->base_weight;
    if (slot_index <= 2U && (candidate->action == (uint8_t)POTREBY_DIRECTOR_HAND ||
        candidate->action == (uint8_t)POTREBY_DIRECTOR_FOOTWORK)) {
        weight = (weight * 125U) / 100U;
    } else if (slot_index >= 3U && slot_index <= 4U &&
        candidate->action == (uint8_t)POTREBY_DIRECTOR_LEG) {
        weight = (weight * 130U) / 100U;
    } else if (slot_index >= 5U && is_attack(candidate->action)) {
        weight = (weight * 120U) / 100U;
    }
    if (previous_action == (int)POTREBY_DIRECTOR_GUARD && is_attack(candidate->action)) {
        weight = (weight * 145U) / 100U;
    } else if (previous_action == (int)POTREBY_DIRECTOR_HAND &&
               candidate->action == (uint8_t)POTREBY_DIRECTOR_LEG) {
        weight = (weight * 135U) / 100U;
    } else if (previous_action == (int)POTREBY_DIRECTOR_LEG &&
               (candidate->action == (uint8_t)POTREBY_DIRECTOR_FOOTWORK ||
                candidate->action == (uint8_t)POTREBY_DIRECTOR_GUARD)) {
        weight = (weight * 125U) / 100U;
    }
    if (context->opponent_is_guarding != 0U && candidate->action == (uint8_t)POTREBY_DIRECTOR_LEG) {
        weight = (weight * 120U) / 100U;
    }
    if (context->opponent_is_attacking != 0U && candidate->action == (uint8_t)POTREBY_DIRECTOR_GUARD) {
        weight = (weight * 170U) / 100U;
    }
    if (context->actor_max_health != 0U &&
        (uint32_t)context->actor_health * 4U < (uint32_t)context->actor_max_health &&
        is_attack(candidate->action)) {
        weight = (weight * 115U) / 100U;
    }
    return weight == 0U ? 1U : weight;
}

static int motif_recent(const PotrebyDirectorHistory *history, uint32_t motif_id) {
    return history != NULL && (history->recent_motif_ids[0] == motif_id ||
        history->recent_motif_ids[1] == motif_id);
}

static int candidate_ids_are_unique(const PotrebyDirectorCandidate *candidates,
                                    size_t candidate_count) {
    for (size_t left = 0U; left < candidate_count; ++left) {
        if (candidates[left].candidate_id == 0U) continue;
        for (size_t right = left + 1U; right < candidate_count; ++right) {
            if (candidates[left].candidate_id == candidates[right].candidate_id) return 0;
        }
    }
    return 1;
}

static int plan_is_well_formed(const PotrebyDirectorPlan *plan) {
    uint32_t expected_total = 0U;
    uint32_t previous_start = 0U;
    uint8_t previous_slot = 0U;
    const uint8_t *durations;
    if (plan == NULL || plan->beat_count < POTREBY_DIRECTOR_MIN_BEATS ||
        plan->beat_count > POTREBY_DIRECTOR_MAX_BEATS ||
        plan->slot_count != POTREBY_DIRECTOR_SLOT_COUNT ||
        plan->mood > (uint8_t)POTREBY_DIRECTOR_MOOD_MASTERY ||
        plan->rhythm > (uint8_t)POTREBY_DIRECTOR_RHYTHM_RUBATO ||
        plan->actor_id == 0U || plan->opponent_id == 0U ||
        plan->actor_id == plan->opponent_id || plan->arena_id == 0U ||
        plan->round_index == 0U || plan->derived_seed == 0U) {
        return 0;
    }
    durations = rhythm_ticks(plan->rhythm);
    if (durations == NULL) return 0;
    for (uint8_t slot = 0U; slot < POTREBY_DIRECTOR_SLOT_COUNT; ++slot) {
        expected_total += durations[slot];
    }
    if (expected_total != plan->total_ticks) return 0;
    for (uint8_t index = 0U; index < plan->beat_count; ++index) {
        const PotrebyDirectorBeat *beat = &plan->beats[index];
        uint32_t expected_start = 0U;
        if (beat->slot_index >= POTREBY_DIRECTOR_SLOT_COUNT) return 0;
        for (uint8_t slot = 0U; slot < beat->slot_index; ++slot) {
            expected_start += durations[slot];
        }
        if (beat->candidate_id == 0U || beat->motif_id == 0U ||
            beat->action > (uint8_t)POTREBY_DIRECTOR_BREATH ||
            beat->transition > (uint8_t)POTREBY_DIRECTOR_TRANSITION_RECENTER ||
            beat->start_tick != expected_start ||
            beat->duration_ticks != durations[beat->slot_index] ||
            beat->blend_frames == 0U || beat->blend_frames > beat->duration_ticks ||
            beat->momentum_permille > 1000U ||
            beat->accent != (uint8_t)((beat->slot_index % 2U) == 0U) ||
            (index > 0U && (beat->slot_index <= previous_slot || beat->start_tick <= previous_start))) {
            return 0;
        }
        previous_slot = beat->slot_index;
        previous_start = beat->start_tick;
    }
    return 1;
}


static PotrebyDirectorStatus choose_candidate(
    DirectorRng *rng,
    const PotrebyDirectorContext *context,
    const PotrebyDirectorCandidate *candidates,
    size_t candidate_count,
    const PotrebyDirectorHistory *history,
    const PotrebyDirectorPlan *plan,
    uint8_t slot_index,
    int previous_action,
    size_t *selected_index_out
) {
    DirectorPoolEntry entries[POTREBY_DIRECTOR_MAX_CANDIDATES];
    uint32_t total = 0U;
    uint32_t fresh_history_total = 0U;
    uint32_t non_previous_total = 0U;
    uint32_t previous_candidate_id = 0U;
    size_t entry_count = 0U;
    uint32_t roll;
    PotrebyDirectorStatus status;

    if (plan->beat_count > 0U) {
        previous_candidate_id = plan->beats[plan->beat_count - 1U].candidate_id;
    }
    for (size_t index = 0U; index < candidate_count; ++index) {
        const PotrebyDirectorCandidate *candidate = &candidates[index];
        uint32_t weight;
        if (!candidate_valid(context, candidate)) continue;
        weight = candidate_weight(candidate, context, slot_index, previous_action);
        if (!motif_recent(history, candidate->motif_id)) fresh_history_total += weight;
        if (candidate->candidate_id != previous_candidate_id) non_previous_total += weight;
        entries[entry_count].candidate_index = index;
        entries[entry_count].weight = weight;
        ++entry_count;
    }
    if (entry_count == 0U) return POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE;

    /* Prefer motifs not used by the previous two completed phrases. */
    for (size_t index = 0U; index < entry_count; ++index) {
        const PotrebyDirectorCandidate *candidate = &candidates[entries[index].candidate_index];
        if (fresh_history_total != 0U && motif_recent(history, candidate->motif_id)) {
            entries[index].weight = 0U;
        }
        /* Avoid the same exact move twice in a row when another legal move exists. */
        if (non_previous_total != 0U && candidate->candidate_id == previous_candidate_id) {
            entries[index].weight = 0U;
        }
        total += entries[index].weight;
    }

    /* If every legal option repeats recent history, allow only a sole legal fallback. */
    if (total == 0U) {
        size_t safe_neutral_index = SIZE_MAX;
        size_t safe_neutral_count = 0U;
        if (fresh_history_total == 0U) {
            for (size_t index = 0U; index < entry_count; ++index) {
                const PotrebyDirectorCandidate *candidate = &candidates[entries[index].candidate_index];
                if ((candidate->flags & (uint8_t)POTREBY_DIRECTOR_CANDIDATE_SAFE_NEUTRAL) != 0U) {
                    safe_neutral_index = index;
                    ++safe_neutral_count;
                }
            }
        }
        if (safe_neutral_count == 1U) {
            *selected_index_out = entries[safe_neutral_index].candidate_index;
            return POTREBY_DIRECTOR_OK;
        }
        if (entry_count != 1U) return POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE;
        entries[0].weight = candidate_weight(&candidates[entries[0].candidate_index],
            context, slot_index, previous_action);
        total = entries[0].weight;
    }
    if (total == 0U) return POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE;

    /* Shrink all weights together if context multipliers exceed the public pool cap. */
    while (total > POTREBY_DIRECTOR_MAX_TOTAL_WEIGHT) {
        total = 0U;
        for (size_t index = 0U; index < entry_count; ++index) {
            entries[index].weight = (entries[index].weight + 1U) / 2U;
            total += entries[index].weight;
        }
    }
    status = rng_bounded(rng, total, &roll);
    if (status != POTREBY_DIRECTOR_OK) return status;
    for (size_t index = 0U; index < entry_count; ++index) {
        if (roll < entries[index].weight) {
            *selected_index_out = entries[index].candidate_index;
            return POTREBY_DIRECTOR_OK;
        }
        roll -= entries[index].weight;
    }
    return POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE;
}

static const uint8_t *rhythm_ticks(uint8_t rhythm) {
    switch ((PotrebyDirectorRhythm)rhythm) {
        case POTREBY_DIRECTOR_RHYTHM_STANDARD: return standard_ticks;
        case POTREBY_DIRECTOR_RHYTHM_SYNCOPATED: return syncopated_ticks;
        case POTREBY_DIRECTOR_RHYTHM_RUBATO: return rubato_ticks;
        default: return NULL;
    }
}

static uint8_t transition_for(int previous_action, uint8_t action) {
    if (previous_action == (int)POTREBY_DIRECTOR_GUARD && is_attack(action)) {
        return (uint8_t)POTREBY_DIRECTOR_TRANSITION_COUNTER;
    }
    if (previous_action == (int)POTREBY_DIRECTOR_HAND && action == (uint8_t)POTREBY_DIRECTOR_LEG) {
        return (uint8_t)POTREBY_DIRECTOR_TRANSITION_COMBO_FOLLOW;
    }
    if (previous_action == (int)POTREBY_DIRECTOR_LEG &&
        (action == (uint8_t)POTREBY_DIRECTOR_GUARD || action == (uint8_t)POTREBY_DIRECTOR_FOOTWORK)) {
        return (uint8_t)POTREBY_DIRECTOR_TRANSITION_RECENTER;
    }
    return (uint8_t)POTREBY_DIRECTOR_TRANSITION_FLOW;
}

static uint8_t derive_mood(const PotrebyDirectorContext *context, const PotrebyDirectorPlan *plan) {
    uint8_t attack_streak = 0U;
    uint8_t max_attack_streak = 0U;
    uint8_t guards = 0U;
    uint8_t unique_actions = 0U;
    uint8_t alternating = 0U;
    uint8_t seen[5] = {0U, 0U, 0U, 0U, 0U};
    int previous = -1;
    for (uint8_t index = 0U; index < plan->beat_count; ++index) {
        const uint8_t action = plan->beats[index].action;
        if (action < 5U && seen[action] == 0U) {
            seen[action] = 1U;
            ++unique_actions;
        }
        if (action == (uint8_t)POTREBY_DIRECTOR_GUARD) ++guards;
        if (is_attack(action)) {
            ++attack_streak;
            if (attack_streak > max_attack_streak) max_attack_streak = attack_streak;
        } else {
            attack_streak = 0U;
        }
        if (previous >= 0 && previous != (int)action) ++alternating;
        previous = (int)action;
    }
    if (context->actor_max_health != 0U &&
        (uint32_t)context->actor_health * 4U < (uint32_t)context->actor_max_health &&
        max_attack_streak >= 2U) {
        return (uint8_t)POTREBY_DIRECTOR_MOOD_DESPERATION;
    }
    if (context->perfect_blocks >= 2U) return (uint8_t)POTREBY_DIRECTOR_MOOD_MASTERY;
    if (plan->beat_count >= 2U && is_attack(plan->beats[plan->beat_count - 1U].action) &&
        is_attack(plan->beats[plan->beat_count - 2U].action)) {
        return (uint8_t)POTREBY_DIRECTOR_MOOD_CLIMAX;
    }
    if (max_attack_streak >= 5U) return (uint8_t)POTREBY_DIRECTOR_MOOD_BURST;
    if (guards >= 4U) return (uint8_t)POTREBY_DIRECTOR_MOOD_GRIND;
    if (guards >= 3U && max_attack_streak < 2U) return (uint8_t)POTREBY_DIRECTOR_MOOD_STALL;
    if (unique_actions >= 4U && alternating >= (uint8_t)(plan->beat_count - 1U)) {
        return (uint8_t)POTREBY_DIRECTOR_MOOD_FLURRY;
    }
    return (uint8_t)POTREBY_DIRECTOR_MOOD_DANCE;
}

static uint16_t next_momentum(uint16_t previous, int previous_action, uint8_t action) {
    uint32_t value = previous;
    if (previous_action < 0) return is_attack(action) ? UINT16_C(180) : UINT16_C(80);
    if (is_attack(action) && is_attack((uint8_t)previous_action)) {
        value += 180U;
    } else if (action == (uint8_t)POTREBY_DIRECTOR_GUARD ||
               action == (uint8_t)POTREBY_DIRECTOR_FOOTWORK) {
        value = (value * 3U) / 4U;
    } else {
        value += 60U;
    }
    if (value > 1000U) value = 1000U;
    return (uint16_t)value;
}

uint64_t potreby_round_director_plan_digest(const PotrebyDirectorPlan *plan) {
    uint64_t hash = UINT64_C(14695981039346656037);
    if (plan == NULL || plan->beat_count > POTREBY_DIRECTOR_MAX_BEATS) return 0U;
    hash = hash_u64(hash, plan->match_seed);
    hash = hash_u64(hash, plan->round_index);
    hash = hash_u64(hash, plan->arena_id);
    hash = hash_u32(hash, plan->actor_id);
    hash = hash_u32(hash, plan->opponent_id);
    hash = hash_u32(hash, plan->start_round_frame);
    hash = hash_u32(hash, plan->derived_seed);
    hash = hash_u32(hash, plan->total_ticks);
    hash = hash_byte(hash, plan->beat_count);
    hash = hash_byte(hash, plan->slot_count);
    hash = hash_byte(hash, plan->mood);
    hash = hash_byte(hash, plan->rhythm);
    for (uint8_t index = 0U; index < plan->beat_count; ++index) {
        const PotrebyDirectorBeat *beat = &plan->beats[index];
        hash = hash_u32(hash, beat->candidate_id);
        hash = hash_u32(hash, beat->motif_id);
        hash = hash_u32(hash, beat->start_tick);
        hash = hash_u32(hash, beat->duration_ticks);
        hash = hash_u32(hash, (uint32_t)beat->input_buttons |
            ((uint32_t)beat->blend_frames << 16U));
        hash = hash_u32(hash, (uint32_t)beat->momentum_permille |
            ((uint32_t)beat->action << 16U) | ((uint32_t)beat->slot_index << 24U));
        hash = hash_u32(hash, (uint32_t)beat->accent | ((uint32_t)beat->transition << 8U));
    }
    return hash;
}

PotrebyDirectorStatus potreby_round_director_generate(
    const PotrebyDirectorContext *context,
    const PotrebyDirectorCandidate *candidates,
    size_t candidate_count,
    const PotrebyDirectorHistory *history,
    PotrebyDirectorPlan *plan_out
) {
    PotrebyDirectorPlan plan;
    DirectorRng rng;
    uint32_t random_value;
    uint8_t beat_count;
    uint8_t previous_action = UINT8_MAX;
    uint16_t momentum = 0U;
    uint32_t tick = 0U;
    const uint8_t *durations;
    PotrebyDirectorStatus status;

    if (context == NULL || candidates == NULL || plan_out == NULL ||
        context->actor_id == 0U || context->opponent_id == 0U ||
        context->actor_id == context->opponent_id || context->arena_id == 0U ||
        context->round_index == 0U || context->actor_max_health == 0U ||
        context->actor_health > context->actor_max_health ||
        context->opponent_max_health == 0U || context->opponent_health > context->opponent_max_health ||
        context->minimum_telegraph_frames > DIRECTOR_MAX_FRAME_VALUE ||
        context->actor_is_ai_controlled > 1U || context->player_input_pending > 1U ||
        context->round_is_active > 1U || context->opponent_is_guarding > 1U ||
        context->opponent_is_attacking > 1U ||
        context->reserved[0] != 0U || context->reserved[1] != 0U) {
        return POTREBY_DIRECTOR_INVALID_ARGUMENT;
    }
    if (context->actor_is_ai_controlled == 0U) return POTREBY_DIRECTOR_NOT_AI_CONTROLLED;
    if (context->player_input_pending != 0U) return POTREBY_DIRECTOR_PLAYER_INPUT_PENDING;
    if (context->round_is_active == 0U) return POTREBY_DIRECTOR_ROUND_NOT_ACTIVE;
    if (context->actor_health == 0U) return POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE;
    if (candidate_count == 0U) return POTREBY_DIRECTOR_EMPTY_CANDIDATES;
    if (candidate_count > POTREBY_DIRECTOR_MAX_CANDIDATES) return POTREBY_DIRECTOR_WEIGHT_LIMIT;
    if (!candidate_ids_are_unique(candidates, candidate_count)) return POTREBY_DIRECTOR_INVALID_ARGUMENT;

    memset(&plan, 0, sizeof(plan));
    plan.match_seed = context->match_seed;
    plan.round_index = context->round_index;
    plan.arena_id = context->arena_id;
    plan.actor_id = context->actor_id;
    plan.opponent_id = context->opponent_id;
    plan.start_round_frame = context->round_elapsed_ticks;
    plan.derived_seed = derive_round_seed(context);
    plan.slot_count = (uint8_t)POTREBY_DIRECTOR_SLOT_COUNT;
    rng_seed(&rng, plan.derived_seed);

    status = rng_bounded(&rng, POTREBY_DIRECTOR_MAX_BEATS - POTREBY_DIRECTOR_MIN_BEATS + 1U, &random_value);
    if (status != POTREBY_DIRECTOR_OK) return status;
    beat_count = (uint8_t)(POTREBY_DIRECTOR_MIN_BEATS + random_value);
    plan.beat_count = 0U;

    status = rng_bounded(&rng, 3U, &random_value);
    if (status != POTREBY_DIRECTOR_OK) return status;
    plan.rhythm = (uint8_t)random_value;
    durations = rhythm_ticks(plan.rhythm);
    if (durations == NULL) return POTREBY_DIRECTOR_INVALID_ARGUMENT;

    for (uint8_t slot = 0U; slot < POTREBY_DIRECTOR_SLOT_COUNT; ++slot) {
        if (slot > 0U) tick += durations[slot - 1U];
        for (uint8_t beat_index = 0U; beat_index < beat_count; ++beat_index) {
            const uint8_t mapped_slot = (uint8_t)(((uint32_t)beat_index * 7U) / (uint32_t)(beat_count - 1U));
            size_t selected_index = 0U;
            const int previous = previous_action == UINT8_MAX ? -1 : (int)previous_action;
            PotrebyDirectorBeat *beat;
            if (mapped_slot != slot) continue;
            status = choose_candidate(&rng, context, candidates, candidate_count,
                history, &plan, slot, previous, &selected_index);
            if (status != POTREBY_DIRECTOR_OK) return status;
            beat = &plan.beats[plan.beat_count];
            beat->candidate_id = candidates[selected_index].candidate_id;
            beat->motif_id = candidates[selected_index].motif_id;
            beat->start_tick = tick;
            beat->duration_ticks = durations[slot];
            beat->input_buttons = candidates[selected_index].input_buttons;
            beat->blend_frames = (uint16_t)(((uint32_t)durations[slot] * 20U + 99U) / 100U);
            beat->momentum_permille = next_momentum(momentum, previous, candidates[selected_index].action);
            beat->action = candidates[selected_index].action;
            beat->slot_index = slot;
            beat->accent = (uint8_t)((slot % 2U) == 0U);
            beat->transition = transition_for(previous, beat->action);
            momentum = beat->momentum_permille;
            previous_action = beat->action;
            ++plan.beat_count;
        }
    }

    for (uint8_t slot = 0U; slot < POTREBY_DIRECTOR_SLOT_COUNT; ++slot) {
        plan.total_ticks += durations[slot];
    }
    plan.mood = derive_mood(context, &plan);
    plan.digest = potreby_round_director_plan_digest(&plan);
    *plan_out = plan;
    return POTREBY_DIRECTOR_OK;
}

static uint32_t fighter_numeric_id(const PotrebyFighterDefinition *definition) {
    if (definition == NULL) return 0U;
    const size_t roster_count = potreby_fighter_roster_count();
    for (size_t index = 0U; index < roster_count; ++index) {
        if (potreby_fighter_at(index) == definition) return (uint32_t)(index + 1U);
    }
    return 0U;
}

PotrebyDirectorStatus potreby_round_director_context_from_match(
    const PotrebyMatch *match,
    uint8_t actor_index,
    uint64_t arena_id,
    uint16_t minimum_telegraph_frames,
    uint8_t actor_is_ai_controlled,
    uint8_t player_input_pending,
    uint8_t perfect_blocks,
    PotrebyDirectorContext *context_out
) {
    PotrebyDirectorContext context;
    const PotrebyFighter *actor;
    const PotrebyFighter *opponent;
    int64_t distance;
    if (match == NULL || context_out == NULL || actor_index >= POTREBY_FIGHTER_COUNT ||
        match->magic != POTREBY_MATCH_MAGIC || match->fighters[0].definition == NULL ||
        match->fighters[1].definition == NULL || arena_id == 0U ||
        minimum_telegraph_frames > DIRECTOR_MAX_FRAME_VALUE ||
        actor_is_ai_controlled > 1U || player_input_pending > 1U) {
        return POTREBY_DIRECTOR_INVALID_ARGUMENT;
    }
    actor = &match->fighters[actor_index];
    opponent = &match->fighters[(uint8_t)(1U - actor_index)];
    memset(&context, 0, sizeof(context));
    context.match_seed = match->seed;
    context.round_index = (uint64_t)match->round_index;
    context.arena_id = arena_id;
    context.actor_id = fighter_numeric_id(actor->definition);
    context.opponent_id = fighter_numeric_id(opponent->definition);
    if (context.actor_id == 0U || context.opponent_id == 0U ||
        context.actor_id == context.opponent_id || context.round_index == 0U) {
        return POTREBY_DIRECTOR_INVALID_ARGUMENT;
    }
    distance = (int64_t)actor->x_px - (int64_t)opponent->x_px;
    if (distance < 0) distance = -distance;
    if (distance > (int64_t)UINT16_MAX) distance = (int64_t)UINT16_MAX;
    context.round_elapsed_ticks = match->round_frame;
    context.distance_px = (uint16_t)distance;
    context.actor_health = actor->health;
    context.actor_max_health = actor->definition->max_health;
    context.opponent_health = opponent->health;
    context.opponent_max_health = opponent->definition->max_health;
    context.minimum_telegraph_frames = minimum_telegraph_frames;
    context.actor_is_ai_controlled = actor_is_ai_controlled;
    context.player_input_pending = player_input_pending;
    context.round_is_active = (uint8_t)(match->state == POTREBY_ROUND_FIGHTING);
    context.opponent_is_guarding = (uint8_t)((opponent->held_buttons &
        (uint16_t)POTREBY_BUTTON_GUARD) != 0U);
    context.opponent_is_attacking = (uint8_t)(opponent->state == POTREBY_STATE_STARTUP ||
        opponent->state == POTREBY_STATE_ACTIVE);
    context.perfect_blocks = perfect_blocks;
    *context_out = context;
    return POTREBY_DIRECTOR_OK;
}

PotrebyDirectorStatus potreby_round_director_playback_init(
    PotrebyDirectorPlayback *playback,
    const PotrebyDirectorPlan *plan,
    uint8_t actor_index,
    uint64_t first_input_sequence
) {
    if (playback == NULL || plan == NULL || actor_index >= POTREBY_FIGHTER_COUNT ||
        first_input_sequence == 0U || plan->beat_count < POTREBY_DIRECTOR_MIN_BEATS ||
        plan->beat_count > POTREBY_DIRECTOR_MAX_BEATS ||
        !plan_is_well_formed(plan) ||
        plan->digest == 0U || plan->digest != potreby_round_director_plan_digest(plan)) {
        return POTREBY_DIRECTOR_INVALID_ARGUMENT;
    }
    memset(playback, 0, sizeof(*playback));
    playback->plan_digest = plan->digest;
    playback->next_sequence = first_input_sequence;
    playback->actor_index = actor_index;
    playback->initialized = 1U;
    return POTREBY_DIRECTOR_OK;
}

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
) {
    PotrebyDirectorContext context;
    const PotrebyDirectorBeat *beat;
    const PotrebyDirectorCandidate *candidate = NULL;
    PotrebyFighter *actor;
    uint32_t elapsed;
    uint64_t sequence;
    PotrebyStatus submit_status;
    PotrebyDirectorStatus status;

    if (playback == NULL || plan == NULL || match == NULL ||
        playback->initialized == 0U || playback->reserved[0] != 0U ||
        playback->reserved[1] != 0U || playback->reserved[2] != 0U ||
        playback->actor_index >= POTREBY_FIGHTER_COUNT ||
        playback->plan_digest != plan->digest || !plan_is_well_formed(plan) ||
        plan->digest != potreby_round_director_plan_digest(plan) ||
        playback->next_beat_index > plan->beat_count) {
        return POTREBY_DIRECTOR_STALE_PLAN;
    }
    if (playback->next_beat_index >= plan->beat_count) return POTREBY_DIRECTOR_PLAN_COMPLETE;
    status = potreby_round_director_context_from_match(match, playback->actor_index,
        arena_id, minimum_telegraph_frames, actor_is_ai_controlled,
        player_input_pending, perfect_blocks, &context);
    if (status != POTREBY_DIRECTOR_OK) return status;
    if (context.actor_is_ai_controlled == 0U) return POTREBY_DIRECTOR_NOT_AI_CONTROLLED;
    if (context.player_input_pending != 0U) return POTREBY_DIRECTOR_PLAYER_INPUT_PENDING;
    if (context.round_is_active == 0U) return POTREBY_DIRECTOR_ROUND_NOT_ACTIVE;
    if (plan->match_seed != context.match_seed || plan->round_index != context.round_index ||
        plan->arena_id != context.arena_id || plan->actor_id != context.actor_id ||
        plan->opponent_id != context.opponent_id || plan->start_round_frame > match->round_frame) {
        return POTREBY_DIRECTOR_STALE_PLAN;
    }

    beat = &plan->beats[playback->next_beat_index];
    elapsed = match->round_frame - plan->start_round_frame;
    if (elapsed < beat->start_tick) return POTREBY_DIRECTOR_BEAT_NOT_DUE;
    if (elapsed > beat->start_tick + beat->duration_ticks) {
        ++playback->next_beat_index;
        return POTREBY_DIRECTOR_BEAT_SKIPPED;
    }

    actor = &match->fighters[playback->actor_index];
    if (actor->state != POTREBY_STATE_IDLE || actor->input_count != 0U) {
        return POTREBY_DIRECTOR_ACTOR_BUSY;
    }
    if (candidates == NULL || candidate_count == 0U) return POTREBY_DIRECTOR_EMPTY_CANDIDATES;
    if (candidate_count > POTREBY_DIRECTOR_MAX_CANDIDATES) return POTREBY_DIRECTOR_WEIGHT_LIMIT;
    for (size_t index = 0U; index < candidate_count; ++index) {
        if (candidates[index].candidate_id == beat->candidate_id) {
            candidate = &candidates[index];
            break;
        }
    }
    if (candidate == NULL || !candidate_valid(&context, candidate) ||
        candidate->input_buttons != beat->input_buttons ||
        candidate->action != beat->action || candidate->motif_id != beat->motif_id) {
        ++playback->next_beat_index;
        return POTREBY_DIRECTOR_BEAT_SKIPPED;
    }

    if (playback->next_sequence == 0U) return POTREBY_DIRECTOR_STALE_PLAN;
    sequence = playback->next_sequence;
    if (sequence <= actor->last_input_sequence) {
        if (actor->last_input_sequence == UINT64_MAX) return POTREBY_DIRECTOR_STALE_PLAN;
        sequence = actor->last_input_sequence + 1U;
    }

    /* Repeated attack buttons need a release edge before the same move can be queued again. */
    if (is_attack(beat->action) && beat->input_buttons == playback->last_dispatched_buttons) {
        submit_status = potreby_match_submit_input(match, playback->actor_index, sequence, 0U);
        if (submit_status != POTREBY_OK) return POTREBY_DIRECTOR_STALE_PLAN;
        playback->last_dispatched_buttons = 0U;
        if (sequence == UINT64_MAX) {
            playback->next_sequence = 0U;
        } else {
            playback->next_sequence = sequence + 1U;
        }
        return POTREBY_DIRECTOR_INPUT_RELEASED;
    }

    submit_status = potreby_match_submit_input(match, playback->actor_index,
        sequence, beat->input_buttons);
    if (submit_status == POTREBY_INPUT_BUFFER_FULL) return POTREBY_DIRECTOR_ACTOR_BUSY;
    if (submit_status != POTREBY_OK) return POTREBY_DIRECTOR_STALE_PLAN;
    playback->last_dispatched_buttons = beat->input_buttons;
    if (sequence == UINT64_MAX) {
        playback->next_sequence = 0U;
    } else {
        playback->next_sequence = sequence + 1U;
    }
    ++playback->next_beat_index;
    return POTREBY_DIRECTOR_INPUT_SUBMITTED;
}

const char *potreby_round_director_status_name(PotrebyDirectorStatus status) {
    switch (status) {
        case POTREBY_DIRECTOR_OK: return "ok";
        case POTREBY_DIRECTOR_INVALID_ARGUMENT: return "invalid_argument";
        case POTREBY_DIRECTOR_NOT_AI_CONTROLLED: return "not_ai_controlled";
        case POTREBY_DIRECTOR_PLAYER_INPUT_PENDING: return "player_input_pending";
        case POTREBY_DIRECTOR_ROUND_NOT_ACTIVE: return "round_not_active";
        case POTREBY_DIRECTOR_EMPTY_CANDIDATES: return "empty_candidates";
        case POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE: return "no_legal_candidate";
        case POTREBY_DIRECTOR_WEIGHT_LIMIT: return "weight_limit";
        case POTREBY_DIRECTOR_RETRY_LIMIT: return "retry_limit";
        case POTREBY_DIRECTOR_PLAN_COMPLETE: return "plan_complete";
        case POTREBY_DIRECTOR_BEAT_NOT_DUE: return "beat_not_due";
        case POTREBY_DIRECTOR_BEAT_SKIPPED: return "beat_skipped";
        case POTREBY_DIRECTOR_ACTOR_BUSY: return "actor_busy";
        case POTREBY_DIRECTOR_INPUT_SUBMITTED: return "input_submitted";
        case POTREBY_DIRECTOR_STALE_PLAN: return "stale_plan";
        case POTREBY_DIRECTOR_INPUT_RELEASED: return "input_released";
        default: return "unknown";
    }
}

const char *potreby_round_director_mood_name(PotrebyDirectorMood mood) {
    switch (mood) {
        case POTREBY_DIRECTOR_MOOD_BURST: return "BURST";
        case POTREBY_DIRECTOR_MOOD_DANCE: return "DANCE";
        case POTREBY_DIRECTOR_MOOD_GRIND: return "GRIND";
        case POTREBY_DIRECTOR_MOOD_FLURRY: return "FLURRY";
        case POTREBY_DIRECTOR_MOOD_CLIMAX: return "CLIMAX";
        case POTREBY_DIRECTOR_MOOD_STALL: return "STALL";
        case POTREBY_DIRECTOR_MOOD_DESPERATION: return "DESPERATION";
        case POTREBY_DIRECTOR_MOOD_MASTERY: return "MASTERY";
        default: return "UNKNOWN";
    }
}

const char *potreby_round_director_rhythm_name(PotrebyDirectorRhythm rhythm) {
    switch (rhythm) {
        case POTREBY_DIRECTOR_RHYTHM_STANDARD: return "STANDARD";
        case POTREBY_DIRECTOR_RHYTHM_SYNCOPATED: return "SYNCOPATED";
        case POTREBY_DIRECTOR_RHYTHM_RUBATO: return "RUBATO";
        default: return "UNKNOWN";
    }
}
