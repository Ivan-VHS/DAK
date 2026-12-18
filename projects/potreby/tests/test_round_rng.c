#include "potreby/round_rng.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_known_park_miller_vector(void) {
    PotrebyRoundRng rng = {0U};
    uint32_t value = 0U;

    assert(potreby_round_rng_seed(&rng, 1U) == POTREBY_ROUND_OK);
    assert(potreby_round_rng_next(&rng, &value) == POTREBY_ROUND_OK);
    assert(value == UINT32_C(48271));
    assert(potreby_round_rng_next(&rng, &value) == POTREBY_ROUND_OK);
    assert(value == UINT32_C(182605794));
    assert(potreby_round_rng_next(&rng, &value) == POTREBY_ROUND_OK);
    assert(value == UINT32_C(1291394886));
}

static void test_seed_normalization_and_stream_replay(void) {
    PotrebyRoundRng left = {0U};
    PotrebyRoundRng right = {0U};
    uint32_t left_value = 0U;
    uint32_t right_value = 0U;

    assert(potreby_round_rng_seed(&left, 0U) == POTREBY_ROUND_OK);
    assert(potreby_round_rng_seed(&right, UINT64_C(2147483646)) == POTREBY_ROUND_OK);
    assert(left.state == 1U);
    assert(right.state == 1U);

    for (uint32_t index = 0U; index < 1000U; ++index) {
        assert(potreby_round_rng_next(&left, &left_value) == POTREBY_ROUND_OK);
        assert(potreby_round_rng_next(&right, &right_value) == POTREBY_ROUND_OK);
        assert(left_value == right_value);
    }
}

static void test_seed_derivation_is_order_sensitive_and_repeatable(void) {
    uint32_t first = 0U;
    uint32_t replay = 0U;
    uint32_t swapped = 0U;

    assert(potreby_round_derive_seed(55U, 2U, 7U, 1U, 2U, &first) == POTREBY_ROUND_OK);
    assert(potreby_round_derive_seed(55U, 2U, 7U, 1U, 2U, &replay) == POTREBY_ROUND_OK);
    assert(potreby_round_derive_seed(55U, 2U, 7U, 2U, 1U, &swapped) == POTREBY_ROUND_OK);
    assert(first == UINT32_C(1956314201));
    assert(first == replay);
    assert(first != swapped);
}

static void test_seed_derivation_rejects_ambiguous_fighters(void) {
    uint32_t seed = 0U;

    assert(potreby_round_derive_seed(1U, 0U, 1U, 1U, 1U, &seed) ==
           POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_derive_seed(1U, 0U, 0U, 1U, 2U, &seed) ==
           POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_derive_seed(1U, 0U, 1U, 0U, 2U, &seed) ==
           POTREBY_ROUND_INVALID_ARGUMENT);
}

static void test_bounded_draw_stays_in_range(void) {
    PotrebyRoundRng rng = {0U};
    uint32_t value = UINT32_MAX;

    assert(potreby_round_rng_seed(&rng, 123456U) == POTREBY_ROUND_OK);
    for (uint32_t index = 0U; index < 10000U; ++index) {
        assert(potreby_round_rng_bounded(&rng, 17U, &value) == POTREBY_ROUND_OK);
        assert(value < 17U);
    }

    {
        const uint32_t state_before = rng.state;
        assert(potreby_round_rng_bounded(&rng, 1U, &value) == POTREBY_ROUND_OK);
        assert(value == 0U);
        assert(rng.state == state_before);
    }
}

static void test_weighted_pick_skips_zero_weight_candidates(void) {
    PotrebyRoundRng rng = {0U};
    const uint32_t weights[] = {0U, 100U, 0U, 900U};
    uint32_t selected = UINT32_MAX;

    assert(potreby_round_rng_seed(&rng, 42U) == POTREBY_ROUND_OK);
    for (uint32_t index = 0U; index < 10000U; ++index) {
        assert(potreby_round_weighted_pick(&rng, weights, 4U, &selected) ==
               POTREBY_ROUND_OK);
        assert(selected == 1U || selected == 3U);
    }
}

static void test_weighted_pick_rejects_invalid_or_unbounded_pools(void) {
    PotrebyRoundRng rng = {0U};
    const uint32_t empty[] = {0U, 0U, 0U};
    const uint32_t excessive[] = {POTREBY_ROUND_MAX_TOTAL_WEIGHT, 1U};
    uint32_t selected = 0U;
    uint32_t too_many[POTREBY_ROUND_MAX_CANDIDATES + 1U] = {0U};

    assert(potreby_round_rng_seed(&rng, 1U) == POTREBY_ROUND_OK);
    assert(potreby_round_weighted_pick(&rng, empty, 3U, &selected) ==
           POTREBY_ROUND_EMPTY_POOL);
    assert(potreby_round_weighted_pick(&rng, excessive, 2U, &selected) ==
           POTREBY_ROUND_WEIGHT_LIMIT);
    assert(potreby_round_weighted_pick(&rng, too_many,
           POTREBY_ROUND_MAX_CANDIDATES + 1U, &selected) ==
           POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_weighted_pick(&rng, empty, 0U, &selected) ==
           POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_weighted_pick(&rng, empty, 3U, NULL) ==
           POTREBY_ROUND_INVALID_ARGUMENT);
    {
        PotrebyRoundRng invalid_rng = {0U};
        const uint32_t one_candidate[] = {1U};
        assert(potreby_round_weighted_pick(&invalid_rng, one_candidate, 1U, &selected) ==
               POTREBY_ROUND_INVALID_ARGUMENT);
    }
}

static void test_invalid_rng_state_is_rejected(void) {
    PotrebyRoundRng rng = {0U};
    uint32_t value = 0U;

    assert(potreby_round_rng_next(&rng, &value) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_bounded(&rng, 8U, &value) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_bounded(&rng, 1U, &value) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_seed(NULL, 1U) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_next(NULL, &value) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_next(&rng, NULL) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_bounded(NULL, 1U, &value) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_bounded(&rng, 0U, &value) == POTREBY_ROUND_INVALID_ARGUMENT);
    assert(potreby_round_rng_bounded(&rng, POTREBY_ROUND_MAX_TOTAL_WEIGHT + 1U, &value) ==
           POTREBY_ROUND_INVALID_ARGUMENT);
}

int main(void) {
    test_known_park_miller_vector();
    test_seed_normalization_and_stream_replay();
    test_seed_derivation_is_order_sensitive_and_repeatable();
    test_seed_derivation_rejects_ambiguous_fighters();
    test_bounded_draw_stays_in_range();
    test_weighted_pick_skips_zero_weight_candidates();
    test_weighted_pick_rejects_invalid_or_unbounded_pools();
    test_invalid_rng_state_is_rejected();

    puts("Potreby round RNG contracts passed.");
    return 0;
}
