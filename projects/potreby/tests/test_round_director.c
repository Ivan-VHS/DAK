#include "potreby/round_director.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define CANDIDATE_FLAGS ((uint8_t)(POTREBY_DIRECTOR_CANDIDATE_ENABLED | \
    POTREBY_DIRECTOR_CANDIDATE_LEGAL_NOW | POTREBY_DIRECTOR_CANDIDATE_TELEGRAPH_READABLE | \
    POTREBY_DIRECTOR_CANDIDATE_COUNTERPLAY_AVAILABLE))

static PotrebyDirectorContext make_context(uint64_t seed) {
    PotrebyDirectorContext c;
    memset(&c, 0, sizeof(c));
    c.match_seed = seed;
    c.round_index = 1U;
    c.arena_id = 7U;
    c.actor_id = 1U;
    c.opponent_id = 2U;
    c.distance_px = 72U;
    c.actor_health = c.actor_max_health = 1000U;
    c.opponent_health = c.opponent_max_health = 1000U;
    c.minimum_telegraph_frames = 3U;
    c.actor_is_ai_controlled = 1U;
    c.round_is_active = 1U;
    return c;
}

static void make_candidates(PotrebyDirectorCandidate candidates[2]) {
    memset(candidates, 0, sizeof(PotrebyDirectorCandidate) * 2U);
    candidates[0] = (PotrebyDirectorCandidate){
        .candidate_id = 101U, .motif_id = 1001U,
        .input_buttons = (uint16_t)POTREBY_BUTTON_LIGHT, .base_weight = 100U,
        .startup_frames = 4U, .recovery_frames = 10U,
        .minimum_distance_px = 0U, .maximum_distance_px = 160U,
        .action = (uint8_t)POTREBY_DIRECTOR_HAND, .flags = CANDIDATE_FLAGS
    };
    candidates[1] = (PotrebyDirectorCandidate){
        .candidate_id = 102U, .motif_id = 1002U,
        .input_buttons = (uint16_t)POTREBY_BUTTON_HEAVY, .base_weight = 90U,
        .startup_frames = 8U, .recovery_frames = 16U,
        .minimum_distance_px = 24U, .maximum_distance_px = 180U,
        .action = (uint8_t)POTREBY_DIRECTOR_LEG, .flags = CANDIDATE_FLAGS
    };
}

static void test_deterministic_eight_slot_phrase(void) {
    PotrebyDirectorContext c = make_context(UINT64_C(0xC0FFEE));
    PotrebyDirectorCandidate candidates[2];
    PotrebyDirectorPlan a, b;
    make_candidates(candidates);
    assert(potreby_round_director_generate(&c, candidates, 2U, NULL, &a) == POTREBY_DIRECTOR_OK);
    assert(potreby_round_director_generate(&c, candidates, 2U, NULL, &b) == POTREBY_DIRECTOR_OK);
    assert(a.digest == b.digest);
    assert(memcmp(a.beats, b.beats, sizeof(a.beats)) == 0);
    assert(a.beat_count >= POTREBY_DIRECTOR_MIN_BEATS);
    assert(a.beat_count <= POTREBY_DIRECTOR_MAX_BEATS);
    assert(a.slot_count == POTREBY_DIRECTOR_SLOT_COUNT);
    assert(a.total_ticks > 0U);
    for (uint8_t i = 0U; i < a.beat_count; ++i) {
        assert(a.beats[i].slot_index < 8U);
        assert(a.beats[i].blend_frames > 0U);
        assert(a.beats[i].accent == (uint8_t)((a.beats[i].slot_index % 2U) == 0U));
    }
}

static void test_ownership_legality_and_seeded_soak(void) {
    PotrebyDirectorCandidate candidates[2];
    make_candidates(candidates);
    for (uint64_t seed = 0U; seed < 500U; ++seed) {
        PotrebyDirectorContext c = make_context(seed * UINT64_C(7919));
        PotrebyDirectorPlan plan;
        assert(potreby_round_director_generate(&c, candidates, 2U, NULL, &plan) == POTREBY_DIRECTOR_OK);
        assert(plan.digest == potreby_round_director_plan_digest(&plan));
    }
    {
        PotrebyDirectorContext c = make_context(3U);
        PotrebyDirectorPlan plan;
        c.actor_is_ai_controlled = 0U;
        assert(potreby_round_director_generate(&c, candidates, 2U, NULL, &plan) == POTREBY_DIRECTOR_NOT_AI_CONTROLLED);
        c.actor_is_ai_controlled = 1U;
        c.player_input_pending = 1U;
        assert(potreby_round_director_generate(&c, candidates, 2U, NULL, &plan) == POTREBY_DIRECTOR_PLAYER_INPUT_PENDING);
        c.player_input_pending = 0U;
        c.round_is_active = 0U;
        assert(potreby_round_director_generate(&c, candidates, 2U, NULL, &plan) == POTREBY_DIRECTOR_ROUND_NOT_ACTIVE);
        c.round_is_active = 1U;
        candidates[0].flags = 0U;
        candidates[1].flags = 0U;
        assert(potreby_round_director_generate(&c, candidates, 2U, NULL, &plan) == POTREBY_DIRECTOR_NO_LEGAL_CANDIDATE);
    }
}

static void test_playback_is_ai_only_and_uses_match_input_queue(void) {
    PotrebyMatch match;
    PotrebyDirectorContext context;
    PotrebyDirectorCandidate candidates[2];
    PotrebyDirectorPlan plan;
    PotrebyDirectorPlayback playback;
    assert(potreby_match_init_seeded(&match, "ivan", "mora", 960U, 99U,
        UINT64_C(0x12345678)) == POTREBY_OK);
    match.fighters[0].x_px = 200;
    match.fighters[1].x_px = 250;
    make_candidates(candidates);
    candidates[1].flags = 0U;
    assert(potreby_round_director_context_from_match(&match, 0U, 9U, 3U,
        1U, 0U, 0U, &context) == POTREBY_DIRECTOR_OK);
    assert(potreby_round_director_generate(&context, candidates, 2U, NULL, &plan) == POTREBY_DIRECTOR_OK);
    assert(potreby_round_director_playback_init(&playback, &plan, 0U, 10U) == POTREBY_DIRECTOR_OK);
    assert(potreby_round_director_playback_step(&playback, &plan, &match, 9U, 3U,
        0U, 0U, 0U, candidates, 2U) == POTREBY_DIRECTOR_NOT_AI_CONTROLLED);
    assert(match.fighters[0].input_count == 0U);
    assert(potreby_round_director_playback_step(&playback, &plan, &match, 9U, 3U,
        1U, 1U, 0U, candidates, 2U) == POTREBY_DIRECTOR_PLAYER_INPUT_PENDING);
    assert(match.fighters[0].input_count == 0U);
    assert(potreby_round_director_playback_step(&playback, &plan, &match, 9U, 3U,
        1U, 0U, 0U, candidates, 2U) == POTREBY_DIRECTOR_INPUT_SUBMITTED);
    assert(match.fighters[0].input_count == 1U);
    assert(match.fighters[0].last_input_sequence == 10U);
    match.round_index = 2U;
    assert(potreby_round_director_playback_step(&playback, &plan, &match, 9U, 3U,
        1U, 0U, 0U, candidates, 2U) == POTREBY_DIRECTOR_STALE_PLAN);
}

int main(void) {
    test_deterministic_eight_slot_phrase();
    test_ownership_legality_and_seeded_soak();
    test_playback_is_ai_only_and_uses_match_input_queue();
    puts("POTREBY_ROUND_DIRECTOR_V1:PASS");
    return 0;
}