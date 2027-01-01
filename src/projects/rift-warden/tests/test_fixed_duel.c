#include "rift_warden/fixed_duel.h"

#include <assert.h>
#include <stdio.h>

static void tick(RwState *s, const RwConfig *c)
{
    assert(rw_step(s, c) == RW_OK);
}
static void ticks(RwState *s, const RwConfig *c, uint32_t n)
{
    while (n-- != 0u) tick(s, c);
}
static void init(RwState *s, const RwConfig *c)
{
    assert(rw_init(s, c) == RW_OK);
    assert(rw_validate_state(s) == RW_OK);
}
static void wait_window(RwState *s, const RwConfig *c, uint16_t window)
{
    uint32_t guard = 0u;
    if (s->boss_mode == RW_BOSS_IDLE) tick(s, c);
    while (s->boss_mode == RW_BOSS_TELEGRAPH &&
           s->telegraph_remaining > window && guard++ < 1000u) tick(s, c);
    assert(guard < 1000u);
    assert(s->boss_mode == RW_BOSS_TELEGRAPH);
}
static void resolve_attack(RwState *s, const RwConfig *c)
{
    uint32_t guard = 0u;
    while (s->boss_mode == RW_BOSS_TELEGRAPH || s->boss_mode == RW_BOSS_ACTIVE) {
        tick(s, c);
        assert(++guard < 1000u);
    }
}
static void strike(RwState *s, const RwConfig *c)
{
    uint32_t i;
    assert(rw_submit_action(s, RW_ACTION_STRIKE, RW_SHIFT_NONE) == RW_OK);
    tick(s, c);
    assert(s->strike_pending == 1u);
    for (i = 0u; i < c->strike_startup_ticks; ++i) tick(s, c);
}

static void test_profile_and_roots(void)
{
    RwConfig c = rw_default_config();
    RwState s;
    assert(c.tick_rate_hz == 120u);
    assert(c.perfect_parry_ticks == 17u);
    assert(c.normal_parry_ticks == 27u);
    assert(c.perfect_shift_ticks == 18u);
    assert(c.counter_window_start_ticks == 54u);
    assert(c.counter_window_end_ticks == 78u);
    assert(c.input_buffer_ticks == 3u);
    init(&s, &c);
    assert(s.player_root_q16[0] == 0 && s.player_root_q16[1] == 0 && s.player_root_q16[2] == 0);
    assert(s.boss_root_q16[0] == 0 && s.boss_root_q16[1] == 0 && s.boss_root_q16[2] == -294912);
    s.player_root_q16[2] = RW_Q16_ONE;
    assert(rw_validate_state(&s) == RW_ILLEGAL_STATE);
}

static void test_input_capacity(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    init(&s, &c);
    assert(rw_submit_action(&s, RW_ACTION_SPACING_LEFT, RW_SHIFT_NONE) == RW_OK);
    assert(rw_submit_action(&s, RW_ACTION_SPACING_RIGHT, RW_SHIFT_NONE) == RW_OK);
    assert(rw_submit_action(&s, RW_ACTION_SPACING_FORWARD, RW_SHIFT_NONE) == RW_OK);
    assert(rw_submit_action(&s, RW_ACTION_SPACING_BACK, RW_SHIFT_NONE) == RW_CAPACITY_EXCEEDED);
    tick(&s, &c);
    assert(s.player_root_q16[0] == 0 && s.player_root_q16[2] == 0);
}

static void test_perfect_parry_and_counter(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    init(&s, &c);
    tick(&s, &c);
    assert(s.boss_attack == RW_ATTACK_BELL_STRIKE);
    wait_window(&s, &c, c.perfect_parry_ticks);
    assert(rw_submit_action(&s, RW_ACTION_PARRY, RW_SHIFT_NONE) == RW_OK);
    tick(&s, &c);
    resolve_attack(&s, &c);
    assert(s.boss_mode == RW_BOSS_STAGGERED);
    assert((s.event_mask & RW_EVENT_PERFECT_PARRY) != 0u);
    assert(s.counter_available == 1u);
    ticks(&s, &c, c.counter_window_start_ticks);
    assert(s.boss_mode == RW_BOSS_STAGGERED);
    assert(rw_submit_action(&s, RW_ACTION_COUNTER, RW_SHIFT_NONE) == RW_OK);
    tick(&s, &c);
    assert((s.event_mask & RW_EVENT_COUNTER) != 0u);
    assert(s.boss_health == s.boss_max_health - 240u);
}

static void test_normal_parry_no_counter(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    init(&s, &c);
    tick(&s, &c);
    wait_window(&s, &c, (uint16_t)(c.perfect_parry_ticks + 2u));
    assert(s.telegraph_remaining > c.perfect_parry_ticks);
    assert(rw_submit_action(&s, RW_ACTION_PARRY, RW_SHIFT_NONE) == RW_OK);
    tick(&s, &c);
    resolve_attack(&s, &c);
    assert(s.boss_mode == RW_BOSS_STAGGERED);
    assert((s.event_mask & RW_EVENT_PERFECT_PARRY) == 0u);
    assert(s.counter_available == 0u);
}

static void test_perfect_shift_is_body_motion_only(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    init(&s, &c);
    tick(&s, &c);
    wait_window(&s, &c, c.perfect_shift_ticks);
    assert(rw_submit_action(&s, RW_ACTION_SHIFT, RW_SHIFT_SLIP) == RW_OK);
    tick(&s, &c);
    resolve_attack(&s, &c);
    assert((s.event_mask & RW_EVENT_PERFECT_SHIFT) != 0u);
    assert(s.counter_available == 1u);
    assert(s.player_root_q16[0] == 0 && s.player_root_q16[1] == 0 && s.player_root_q16[2] == 0);
    assert(s.boss_root_q16[2] == -294912);
    assert(s.head_lean_q15 != 0);
}

static void test_wrong_shift_is_not_perfect(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    init(&s, &c);
    tick(&s, &c);
    wait_window(&s, &c, c.perfect_shift_ticks);
    assert(rw_submit_action(&s, RW_ACTION_SHIFT, RW_SHIFT_RIFT) == RW_OK);
    tick(&s, &c);
    resolve_attack(&s, &c);
    assert((s.event_mask & RW_EVENT_PERFECT_SHIFT) == 0u);
    assert(s.player_health < s.player_max_health);
}

static void test_strike_startup_and_three_hit_chain(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    init(&s, &c);
    s.boss_mode = RW_BOSS_RECOVERY;
    s.boss_attack = RW_ATTACK_BELL_STRIKE;
    s.recovery_remaining = 800u;
    strike(&s, &c);
    assert(s.boss_health == 920u && s.player_combo_count == 1u);
    strike(&s, &c);
    assert(s.boss_health == 820u && s.player_combo_count == 2u);
    assert(s.player_combo_multiplier_permille == 1250u);
    strike(&s, &c);
    assert(s.boss_health == 700u && s.player_combo_count == 3u);
    assert(s.player_combo_multiplier_permille == 1500u);
    strike(&s, &c);
    assert(s.boss_health == 620u && s.player_combo_count == 1u);
}

static void test_double_ruin_gap(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    uint32_t guard = 0u;
    init(&s, &c);
    s.boss_health = 600u;
    tick(&s, &c);
    assert(s.phase == RW_PHASE_FRACTURE);
    tick(&s, &c);
    assert(s.boss_attack == RW_ATTACK_DOUBLE_RUIN && s.sequence_length == 2u);
    while (s.boss_mode != RW_BOSS_SEQUENCE_GAP && guard++ < 1000u) tick(&s, &c);
    assert(guard < 1000u);
    assert(s.sequence_step == 1u && s.sequence_gap_remaining == 72u);
}

static void test_kings_measure_irregular_gaps(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    uint32_t guard = 0u;
    init(&s, &c);
    s.boss_health = 300u;
    tick(&s, &c);
    assert(s.phase == RW_PHASE_LAST_WARDEN);
    tick(&s, &c);
    assert(s.boss_attack == RW_ATTACK_KINGS_MEASURE && s.sequence_length == 3u);
    while (s.boss_mode != RW_BOSS_SEQUENCE_GAP && guard++ < 1000u) tick(&s, &c);
    assert(guard < 1000u && s.sequence_gap_remaining == 36u);
    ticks(&s, &c, s.sequence_gap_remaining);
    assert(s.sequence_step == 1u);
    guard = 0u;
    while (s.boss_mode != RW_BOSS_SEQUENCE_GAP && guard++ < 1000u) tick(&s, &c);
    assert(guard < 1000u && s.sequence_gap_remaining == 60u);
}

static void test_rage_after_five_undamaged_hits(void)
{
    RwState s;
    RwConfig c = rw_default_config();
    uint32_t i;
    init(&s, &c);
    s.boss_mode = RW_BOSS_RECOVERY;
    s.boss_attack = RW_ATTACK_BELL_STRIKE;
    s.recovery_remaining = 1000u;
    for (i = 0u; i < 5u; ++i) strike(&s, &c);
    assert(s.consecutive_hits >= 5u);
    assert(s.rage_active == 1u);
    assert((s.event_mask & RW_EVENT_RAGE_STARTED) != 0u);
    assert(s.player_health == s.player_max_health);
}

static void test_deterministic_hash(void)
{
    RwState a, b;
    RwConfig c = rw_default_config();
    uint32_t i;
    init(&a, &c);
    init(&b, &c);
    for (i = 0u; i < 400u; ++i) {
        if (i == 10u) {
            assert(rw_submit_action(&a, RW_ACTION_PARRY, RW_SHIFT_NONE) == RW_OK);
            assert(rw_submit_action(&b, RW_ACTION_PARRY, RW_SHIFT_NONE) == RW_OK);
        }
        if (i == 200u) {
            assert(rw_submit_action(&a, RW_ACTION_SHIFT, RW_SHIFT_SLIP) == RW_OK);
            assert(rw_submit_action(&b, RW_ACTION_SHIFT, RW_SHIFT_SLIP) == RW_OK);
        }
        tick(&a, &c);
        tick(&b, &c);
        assert(rw_state_hash(&a) == rw_state_hash(&b));
    }
}

int main(void)
{
    RwConfig c = rw_default_config();
    c.tick_rate_hz = 60u;
    assert(rw_config_validate(&c) == RW_INVALID_ARGUMENT);
    test_profile_and_roots();
    test_input_capacity();
    test_perfect_parry_and_counter();
    test_normal_parry_no_counter();
    test_perfect_shift_is_body_motion_only();
    test_wrong_shift_is_not_perfect();
    test_strike_startup_and_three_hit_chain();
    test_double_ruin_gap();
    test_kings_measure_irregular_gaps();
    test_rage_after_five_undamaged_hits();
    test_deterministic_hash();
    puts("RIFT WARDEN fixed-duel tests: OK");
    return 0;
}
