#include "dak/game/potreby_combat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct Fixture {
    DakGameWorld world;
    DakGameEntitySlot entities[8];
    DakGameInputEvent inputs[8];
    DakGameEvent events[16];
    DakGameEntity p1, p2;
    PotrebyMatch match;
    PotrebyStepReport report;
} Fixture;

static void setup(Fixture *f, uint32_t id1, uint32_t id2) {
    DakGameWorldConfig c = {0};
    DakGameTransform a = {0,0,0,DAK_GAME_ENGINE_Q16_ONE,DAK_GAME_ENGINE_Q16_ONE};
    DakGameTransform b = {DAK_GAME_ENGINE_Q16_ONE,0,0,DAK_GAME_ENGINE_Q16_ONE,DAK_GAME_ENGINE_Q16_ONE};
    memset(f,0,sizeof(*f));
    c.struct_size=(uint32_t)sizeof(c); c.abi_major=DAK_GAME_ENGINE_ABI_MAJOR;
    c.abi_minor=DAK_GAME_ENGINE_ABI_MINOR; c.tick_rate_hz=POTREBY_COMBAT_TICK_HZ;
    c.max_substeps_per_advance=1U; c.max_backlog_ticks=4U;
    c.max_frame_delta_ns=UINT64_C(25000000); c.world_generation=77U;
    assert(dak_game_world_init(&f->world,&c,f->entities,8U,f->inputs,8U,f->events,16U)==DAK_GAME_OK);
    assert(dak_game_entity_create(&f->world,&f->p1)==DAK_GAME_OK);
    assert(dak_game_entity_create(&f->world,&f->p2)==DAK_GAME_OK);
    assert(dak_game_entity_set_transform(&f->world,f->p1,&a)==DAK_GAME_OK);
    assert(dak_game_entity_set_transform(&f->world,f->p2,&b)==DAK_GAME_OK);
    assert(potreby_match_init(&f->match,&f->world,f->p1,id1,f->p2,id2)==POTREBY_OK);
}

static PotrebyStatus tick(Fixture *f,uint32_t a,uint32_t b) {
    DakGameAdvanceReport r={0};
    assert(dak_game_world_advance(&f->world,UINT64_C(16666667),&r)==DAK_GAME_OK);
    assert(r.steps_completed==1U);
    return potreby_match_step(&f->match,&f->world,(PotrebyInput){a,0U},(PotrebyInput){b,0U},&f->report);
}

static void roster_test(void) {
    uint32_t i;
    assert(potreby_fighter_count()==8U);
    for(i=0U;i<8U;++i){
        const PotrebyFighterDefinition *f=potreby_fighter_at(i);
        assert(f!=NULL && f->name!=NULL && f->role!=NULL);
        assert(f->light.damage>0U && f->heavy.damage>f->light.damage);
        assert(f->special.damage>f->heavy.damage);
        assert(potreby_fighter_by_id(f->id)==f);
    }
    assert(potreby_fighter_at(8U)==NULL);
    assert(potreby_fighter_by_id(9999U)==NULL);
}

static void combat_guard_test(void) {
    Fixture f;
    setup(&f,1001U,1002U);
    assert(tick(&f,POTREBY_LIGHT,POTREBY_NEUTRAL)==POTREBY_OK);
    assert((f.report.flags&POTREBY_P1_STARTED)!=0U);
    assert(f.report.p2_health==960);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_GUARD)==POTREBY_OK);
    assert((f.report.flags&POTREBY_P1_HIT)!=0U);
    assert((f.report.flags&POTREBY_P1_BLOCKED)!=0U);
    assert(f.report.damage_to_p2>0U && f.report.damage_to_p2<52U);
    assert(f.report.p2_stamina<100);
}

static void range_and_round_test(void) {
    Fixture f;
    DakGameTransform far={6*DAK_GAME_ENGINE_Q16_ONE,0,0,DAK_GAME_ENGINE_Q16_ONE,DAK_GAME_ENGINE_Q16_ONE};
    uint32_t i;
    setup(&f,1001U,1002U);
    assert(dak_game_entity_set_transform(&f.world,f.p2,&far)==DAK_GAME_OK);
    assert(tick(&f,POTREBY_LIGHT,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert((f.report.flags&POTREBY_P1_WHIFF)!=0U && f.report.damage_to_p2==0U);

    setup(&f,1001U,1002U);
    f.match.player2.health=1;
    assert(tick(&f,POTREBY_LIGHT,POTREBY_NEUTRAL)==POTREBY_OK);
    for(i=0U;i<2U;++i) assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(f.match.round_over==1U && f.match.rounds_p1==1U);
    assert(potreby_match_next_round(&f.match)==POTREBY_OK);
    f.match.player2.health=1;
    assert(tick(&f,POTREBY_LIGHT,POTREBY_NEUTRAL)==POTREBY_OK);
    for(i=0U;i<2U;++i) assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(f.match.match_over==1U && f.match.rounds_p1==2U);
    assert(potreby_match_next_round(&f.match)==POTREBY_MATCH_OVER);
}

static void stale_handle_test(void) {
    Fixture f;
    DakGameAdvanceReport r={0};
    setup(&f,1001U,1002U);
    assert(dak_game_entity_destroy(&f.world,f.p2)==DAK_GAME_OK);
    assert(dak_game_world_advance(&f.world,UINT64_C(16666667),&r)==DAK_GAME_OK);
    assert(potreby_match_step(&f.match,&f.world,(PotrebyInput){0U,0U},
        (PotrebyInput){0U,0U},&f.report)==POTREBY_STALE_ENTITY);
}

int main(void) {
    assert(strcmp(potreby_status_name(POTREBY_OK),"ok")==0);
    roster_test(); combat_guard_test(); range_and_round_test(); stale_handle_test();
    puts("POTREBY_COMBAT_CORE: PASS");
    return 0;
}
