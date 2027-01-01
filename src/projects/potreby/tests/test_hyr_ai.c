#include "potreby/hyr_ai.h"
#include <assert.h>
#include <stdio.h>

static void setup(PotrebyMatch *m,uint64_t seed) {
    assert(potreby_match_init_seeded(m,"ivan","mora",960U,99U,seed)==POTREBY_OK);
}
static void close_fighters(PotrebyMatch *m) {
    m->fighters[0].x_px=300; m->fighters[0].previous_x_px=300;
    m->fighters[1].x_px=340; m->fighters[1].previous_x_px=340;
}
static void test_approach(void) {
    PotrebyMatch m; PotrebyHyrAiAgent a; PotrebyHyrAiDecision d;
    setup(&m,UINT64_C(0x48595201));
    assert(potreby_hyr_ai_init(&a,1U,POTREBY_HYR_AI_STYLE_AGGRESSOR)==POTREBY_HYR_AI_OK);
    assert(potreby_hyr_ai_decide(&m,&a,&d)==POTREBY_HYR_AI_OK);
    assert(d.action==POTREBY_HYR_AI_ACTION_APPROACH);
    assert(d.buttons==POTREBY_BUTTON_LEFT);
}
static void test_heavy_punish(void) {
    PotrebyMatch m; PotrebyHyrAiAgent a; PotrebyHyrAiDecision d;
    setup(&m,UINT64_C(0x48595202)); close_fighters(&m);
    assert(potreby_hyr_ai_init(&a,0U,POTREBY_HYR_AI_STYLE_AGGRESSOR)==POTREBY_HYR_AI_OK);
    assert(potreby_hyr_ai_decide(&m,&a,&d)==POTREBY_HYR_AI_OK);
    assert(d.action==POTREBY_HYR_AI_ACTION_ATTACK_HEAVY);
    assert(d.buttons==POTREBY_BUTTON_HEAVY);
}
static void test_recovery_maps_to_special(void) {
    PotrebyMatch m; PotrebyHyrAiAgent a; PotrebyHyrAiDecision d;
    setup(&m,UINT64_C(0x48595203)); close_fighters(&m);
    m.fighters[1].state=POTREBY_STATE_RECOVERY;
    m.fighters[1].current_move=POTREBY_MOVE_HEAVY;
    assert(potreby_hyr_ai_init(&a,0U,POTREBY_HYR_AI_STYLE_DUELIST)==POTREBY_HYR_AI_OK);
    assert(potreby_hyr_ai_decide(&m,&a,&d)==POTREBY_HYR_AI_OK);
    assert(d.action==POTREBY_HYR_AI_ACTION_ABILITY);
    assert(d.buttons==POTREBY_BUTTON_SPECIAL);
    assert(d.reason==POTREBY_HYR_AI_REASON_COUNTER_RECOVERY);
}
static void test_telegraph_evade_is_direction_only(void) {
    PotrebyMatch m; PotrebyHyrAiAgent a; PotrebyHyrAiDecision d;
    setup(&m,UINT64_C(0x48595204)); close_fighters(&m);
    m.fighters[1].state=POTREBY_STATE_STARTUP;
    m.fighters[1].current_move=POTREBY_MOVE_HEAVY;
    m.fighters[1].state_frames=8U;
    assert(potreby_hyr_ai_init(&a,0U,POTREBY_HYR_AI_STYLE_DUELIST)==POTREBY_HYR_AI_OK);
    assert(potreby_hyr_ai_decide(&m,&a,&d)==POTREBY_HYR_AI_OK);
    assert(d.action==POTREBY_HYR_AI_ACTION_DODGE_LEFT);
    assert(d.buttons==POTREBY_BUTTON_LEFT);
}
static void test_hitstop_and_queue(void) {
    PotrebyMatch m; PotrebyHyrAiAgent a; PotrebyHyrAiDecision d;
    setup(&m,UINT64_C(0x48595205));
    assert(potreby_hyr_ai_init(&a,1U,POTREBY_HYR_AI_STYLE_AGGRESSOR)==POTREBY_HYR_AI_OK);
    m.hitstop_remaining=2U;
    assert(potreby_hyr_ai_submit(&m,&a,1U,&d)==POTREBY_HYR_AI_OK);
    assert(d.action==POTREBY_HYR_AI_ACTION_WAIT && d.buttons==0U);
    assert(m.fighters[1].input_count==1U);
}
static void test_step_generation_and_reset(void) {
    PotrebyMatch m,n; PotrebyHyrAiAgent a; PotrebyHyrAiDecision d;
    setup(&m,UINT64_C(0x48595206)); setup(&n,UINT64_C(0x48595207));
    assert(potreby_hyr_ai_init(&a,1U,POTREBY_HYR_AI_STYLE_BREAKER)==POTREBY_HYR_AI_OK);
    assert(potreby_hyr_ai_decide(&m,&a,&d)==POTREBY_HYR_AI_OK);
    assert(potreby_hyr_ai_decide(&m,&a,&d)==POTREBY_HYR_AI_DUPLICATE_STEP);
    assert(potreby_hyr_ai_decide(&n,&a,&d)==POTREBY_HYR_AI_STALE_MATCH);
    assert(potreby_hyr_ai_reset(&a,0U)==POTREBY_HYR_AI_OK);
    assert(potreby_hyr_ai_decide(&n,&a,&d)==POTREBY_HYR_AI_OK);
}
static void test_invalid_agent_and_match_end(void) {
    PotrebyMatch m; PotrebyHyrAiAgent a; PotrebyHyrAiDecision d;
    setup(&m,UINT64_C(0x48595208));
    assert(potreby_hyr_ai_init(&a,2U,POTREBY_HYR_AI_STYLE_AGGRESSOR)==POTREBY_HYR_AI_INVALID_ARGUMENT);
    assert(potreby_hyr_ai_init(&a,0U,POTREBY_HYR_AI_STYLE_AGGRESSOR)==POTREBY_HYR_AI_OK);
    m.state=POTREBY_MATCH_OVER;
    assert(potreby_hyr_ai_decide(&m,&a,&d)==POTREBY_HYR_AI_MATCH_FINISHED);
}
int main(void) {
    test_approach(); test_heavy_punish(); test_recovery_maps_to_special();
    test_telegraph_evade_is_direction_only(); test_hitstop_and_queue();
    test_step_generation_and_reset(); test_invalid_agent_and_match_end();
    puts("Potreby HopeYouRise adapter tests passed.");
    return 0;
}
