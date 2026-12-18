#ifndef POTREBY_ROUND_RNG_H
#define POTREBY_ROUND_RNG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_ROUND_RNG_ABI_MAJOR 1U
#define POTREBY_ROUND_RNG_ABI_MINOR 0U
#define POTREBY_ROUND_MAX_CANDIDATES 32U
#define POTREBY_ROUND_MAX_TOTAL_WEIGHT UINT32_C(1000000)

typedef enum PotrebyRoundStatus {
    POTREBY_ROUND_OK = 0,
    POTREBY_ROUND_INVALID_ARGUMENT,
    POTREBY_ROUND_EMPTY_POOL,
    POTREBY_ROUND_WEIGHT_LIMIT,
    POTREBY_ROUND_RETRY_LIMIT
} PotrebyRoundStatus;

typedef struct PotrebyRoundRng {
    uint32_t state;
} PotrebyRoundRng;

/*
 * Seeded Park-Miller stream (multiplier 48271, modulus 2147483647).
 * State is always in [1, 2147483646]. The stream is deterministic and
 * independent of wall-clock time, host rendering and platform float rules.
 */
PotrebyRoundStatus potreby_round_rng_seed(PotrebyRoundRng *rng, uint64_t seed);
PotrebyRoundStatus potreby_round_rng_next(PotrebyRoundRng *rng, uint32_t *value_out);

/*
 * Return a value in [0, upper_bound) using rejection sampling. Bounds are
 * deliberately capped so the candidate-selection path has finite work.
 * upper_bound == 1 returns zero without consuming the stream.
 */
PotrebyRoundStatus potreby_round_rng_bounded(
    PotrebyRoundRng *rng,
    uint32_t upper_bound,
    uint32_t *value_out
);

/*
 * Derive a stable per-round seed from match, round, arena and ordered fighter
 * identities. Fighter IDs must be nonzero and distinct; arena_id must be
 * nonzero. A zero match_seed and round_index zero are valid inputs.
 */
PotrebyRoundStatus potreby_round_derive_seed(
    uint64_t match_seed,
    uint64_t round_index,
    uint64_t arena_id,
    uint32_t fighter_a_id,
    uint32_t fighter_b_id,
    uint32_t *seed_out
);

/*
 * Select one candidate from a bounded integer-weight pool. Zero weights are
 * ignored. The total positive weight must be <= POTREBY_ROUND_MAX_TOTAL_WEIGHT.
 */
PotrebyRoundStatus potreby_round_weighted_pick(
    PotrebyRoundRng *rng,
    const uint32_t *weights,
    size_t weight_count,
    uint32_t *index_out
);

#ifdef __cplusplus
}
#endif

#endif
