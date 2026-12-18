#include "potreby/round_rng.h"

#define POTREBY_PM_MODULUS UINT64_C(2147483647)
#define POTREBY_PM_RANGE UINT32_C(2147483646)
#define POTREBY_PM_MULTIPLIER UINT64_C(48271)
#define POTREBY_BOUNDED_MAX_ATTEMPTS 16U
#define POTREBY_SEED_DOMAIN UINT64_C(0x50545259)

static int rng_state_valid(const PotrebyRoundRng *rng) {
    return rng != NULL && rng->state > 0U &&
           rng->state < (uint32_t)POTREBY_PM_MODULUS;
}

static uint64_t fold_seed(uint64_t state, uint64_t value) {
    const uint64_t reduced = value % POTREBY_PM_MODULUS;
    return ((state * POTREBY_PM_MULTIPLIER) + reduced) % POTREBY_PM_MODULUS;
}

PotrebyRoundStatus potreby_round_rng_seed(PotrebyRoundRng *rng, uint64_t seed) {
    uint64_t normalized;

    if (rng == NULL) return POTREBY_ROUND_INVALID_ARGUMENT;

    normalized = seed % (POTREBY_PM_MODULUS - UINT64_C(1));
    if (normalized == 0U) normalized = UINT64_C(1);
    rng->state = (uint32_t)normalized;
    return POTREBY_ROUND_OK;
}

PotrebyRoundStatus potreby_round_rng_next(PotrebyRoundRng *rng, uint32_t *value_out) {
    uint64_t next_state;

    if (!rng_state_valid(rng) || value_out == NULL) {
        return POTREBY_ROUND_INVALID_ARGUMENT;
    }

    next_state = ((uint64_t)rng->state * POTREBY_PM_MULTIPLIER) % POTREBY_PM_MODULUS;
    if (next_state == 0U) return POTREBY_ROUND_INVALID_ARGUMENT;

    rng->state = (uint32_t)next_state;
    *value_out = rng->state;
    return POTREBY_ROUND_OK;
}

PotrebyRoundStatus potreby_round_rng_bounded(
    PotrebyRoundRng *rng,
    uint32_t upper_bound,
    uint32_t *value_out
) {
    uint32_t attempt;
    uint32_t limit;

    if (!rng_state_valid(rng) || value_out == NULL || upper_bound == 0U ||
        upper_bound > POTREBY_ROUND_MAX_TOTAL_WEIGHT) {
        return POTREBY_ROUND_INVALID_ARGUMENT;
    }
    if (upper_bound == 1U) {
        *value_out = 0U;
        return POTREBY_ROUND_OK;
    }

    limit = POTREBY_PM_RANGE - (POTREBY_PM_RANGE % upper_bound);
    for (attempt = 0U; attempt < POTREBY_BOUNDED_MAX_ATTEMPTS; ++attempt) {
        uint32_t raw_value = 0U;
        uint32_t sample;
        PotrebyRoundStatus status = potreby_round_rng_next(rng, &raw_value);
        if (status != POTREBY_ROUND_OK) return status;

        sample = raw_value - 1U;
        if (sample < limit) {
            *value_out = sample % upper_bound;
            return POTREBY_ROUND_OK;
        }
    }

    return POTREBY_ROUND_RETRY_LIMIT;
}

PotrebyRoundStatus potreby_round_derive_seed(
    uint64_t match_seed,
    uint64_t round_index,
    uint64_t arena_id,
    uint32_t fighter_a_id,
    uint32_t fighter_b_id,
    uint32_t *seed_out
) {
    uint64_t state;

    if (seed_out == NULL || arena_id == 0U || fighter_a_id == 0U ||
        fighter_b_id == 0U || fighter_a_id == fighter_b_id) {
        return POTREBY_ROUND_INVALID_ARGUMENT;
    }

    state = fold_seed(POTREBY_SEED_DOMAIN, match_seed);
    state = fold_seed(state, round_index);
    state = fold_seed(state, arena_id);
    state = fold_seed(state, (uint64_t)fighter_a_id);
    state = fold_seed(state, (uint64_t)fighter_b_id);
    if (state == 0U) state = UINT64_C(1);

    *seed_out = (uint32_t)state;
    return POTREBY_ROUND_OK;
}

PotrebyRoundStatus potreby_round_weighted_pick(
    PotrebyRoundRng *rng,
    const uint32_t *weights,
    size_t weight_count,
    uint32_t *index_out
) {
    uint64_t total_weight = 0U;
    uint32_t roll = 0U;
    size_t index;
    PotrebyRoundStatus status;

    if (!rng_state_valid(rng) || weights == NULL || index_out == NULL ||
        weight_count == 0U || weight_count > (size_t)POTREBY_ROUND_MAX_CANDIDATES) {
        return POTREBY_ROUND_INVALID_ARGUMENT;
    }

    for (index = 0U; index < weight_count; ++index) {
        const uint32_t weight = weights[index];
        if (weight > POTREBY_ROUND_MAX_TOTAL_WEIGHT ||
            total_weight > (uint64_t)POTREBY_ROUND_MAX_TOTAL_WEIGHT - (uint64_t)weight) {
            return POTREBY_ROUND_WEIGHT_LIMIT;
        }
        total_weight += (uint64_t)weight;
    }

    if (total_weight == 0U) return POTREBY_ROUND_EMPTY_POOL;

    status = potreby_round_rng_bounded(rng, (uint32_t)total_weight, &roll);
    if (status != POTREBY_ROUND_OK) return status;

    total_weight = 0U;
    for (index = 0U; index < weight_count; ++index) {
        total_weight += (uint64_t)weights[index];
        if ((uint64_t)roll < total_weight) {
            *index_out = (uint32_t)index;
            return POTREBY_ROUND_OK;
        }
    }

    return POTREBY_ROUND_INVALID_ARGUMENT;
}
