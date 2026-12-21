#include "dak/game/potreby_combat.h"
#include "dak/game/potreby_scene.h"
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

static void setup_quiet(Fixture *f, uint32_t id1, uint32_t id2) {
    setup(f, id1, id2);
    /* Keep non-scene combat tests focused; the cinematic test uses the default live director. */
    f->match.chaos_chain_active = 1U;
    f->match.chaos_chain_length = 0U;
    f->match.chaos_chain_cursor = 0U;
}

static PotrebyStatus tick(Fixture *f,uint32_t a,uint32_t b) {
    DakGameAdvanceReport r={0};
    assert(dak_game_world_advance(&f->world,UINT64_C(16666667),&r)==DAK_GAME_OK);
    assert(r.steps_completed==1U);
    return potreby_match_step(&f->match,&f->world,(PotrebyInput){a,0U},(PotrebyInput){b,0U},&f->report);
}

static void roster_test(void) {
    uint32_t i;
    assert(potreby_fighter_count()==2U);
    for(i=0U;i<2U;++i){
        const PotrebyFighterDefinition *f=potreby_fighter_at(i);
        assert(f!=NULL && f->name!=NULL && f->role!=NULL);
        assert(f->light.damage>0U && f->heavy.damage>f->light.damage);
        assert(f->special.damage>f->heavy.damage);
        assert(potreby_fighter_by_id(f->id)==f);
    }
    assert(strcmp(potreby_fighter_at(0U)->name,"Ivan")==0);
    assert(strcmp(potreby_fighter_at(1U)->name,"Mora")==0);
    assert(potreby_fighter_at(2U)==NULL);
    assert(potreby_fighter_by_id(9999U)==NULL);
}

static void combat_guard_test(void) {
    Fixture f;
    setup_quiet(&f,1001U,1002U);
    assert(tick(&f,POTREBY_LIGHT,POTREBY_NEUTRAL)==POTREBY_OK);
    assert((f.report.flags&POTREBY_P1_STARTED)!=0U);
    assert(f.report.p2_health==985);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_GUARD)==POTREBY_OK);
    assert((f.report.flags&POTREBY_P1_HIT)!=0U);
    assert((f.report.flags&POTREBY_P1_BLOCKED)!=0U);
    assert(f.report.damage_to_p2>0U && f.report.damage_to_p2<52U);
    assert(f.report.p2_stamina==114); /* Mora starts at 120; a blocked hit costs 6. */
}

static void range_and_round_test(void) {
    Fixture f;
    DakGameTransform far={6*DAK_GAME_ENGINE_Q16_ONE,0,0,DAK_GAME_ENGINE_Q16_ONE,DAK_GAME_ENGINE_Q16_ONE};
    uint32_t i;
    setup_quiet(&f,1001U,1002U);
    assert(dak_game_entity_set_transform(&f.world,f.p2,&far)==DAK_GAME_OK);
    assert(tick(&f,POTREBY_LIGHT,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert(tick(&f,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
    assert((f.report.flags&POTREBY_P1_WHIFF)!=0U && f.report.damage_to_p2==0U);

    setup_quiet(&f,1001U,1002U);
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
    setup_quiet(&f,1001U,1002U);
    assert(dak_game_entity_destroy(&f.world,f.p2)==DAK_GAME_OK);
    assert(dak_game_world_advance(&f.world,UINT64_C(16666667),&r)==DAK_GAME_OK);
    assert(potreby_match_step(&f.match,&f.world,(PotrebyInput){0U,0U},
        (PotrebyInput){0U,0U},&f.report)==POTREBY_STALE_ENTITY);
}

static void cinematic_chaos_test(void) {
    Fixture left, right;
    uint32_t tick_index, saw_move=0U, saw_zone=0U, saw_throw=0U;
    uint32_t saw_lucky=0U, saw_chain=0U, saw_multihit=0U;
    setup(&left,1001U,1002U);
    setup(&right,1001U,1002U);
    assert(left.match.chaos_seed==right.match.chaos_seed);
    assert(potreby_match_init_seeded(&left.match,&left.world,left.p1,1001U,
        left.p2,1002U,UINT64_C(0xC1A05EED12345678))==POTREBY_OK);
    assert(potreby_match_init_seeded(&right.match,&right.world,right.p1,1001U,
        right.p2,1002U,UINT64_C(0xC1A05EED12345678))==POTREBY_OK);
    assert(potreby_match_init_seeded(&right.match,&right.world,right.p1,1001U,
        right.p2,1002U,0U)==POTREBY_INVALID_ARGUMENT);
    assert(left.match.chaos_seed==right.match.chaos_seed);
    left.match.player1.health=50000;
    left.match.player2.health=50000;
    right.match.player1.health=50000;
    right.match.player2.health=50000;

    for(tick_index=0U;tick_index<900U;++tick_index) {
        uint32_t i;
        DakGameTransform left_p1={0}, left_p2={0}, right_p1={0}, right_p2={0};
        assert(tick(&left,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
        assert(tick(&right,POTREBY_NEUTRAL,POTREBY_NEUTRAL)==POTREBY_OK);
        assert(left.report.scene_event_count<=POTREBY_SCENE_MAX_EVENTS);
        assert(memcmp(&left.report,&right.report,sizeof(left.report))==0);
        assert(left.match.chaos_chain_length==0U ||
            (left.match.chaos_chain_length>=POTREBY_CHAOS_CHAIN_MIN &&
             left.match.chaos_chain_length<=POTREBY_CHAOS_CHAIN_MAX));
        assert(dak_game_entity_get_transform(&left.world,left.p1,&left_p1)==DAK_GAME_OK);
        assert(dak_game_entity_get_transform(&left.world,left.p2,&left_p2)==DAK_GAME_OK);
        assert(dak_game_entity_get_transform(&right.world,right.p1,&right_p1)==DAK_GAME_OK);
        assert(dak_game_entity_get_transform(&right.world,right.p2,&right_p2)==DAK_GAME_OK);
        assert(memcmp(&left_p1,&right_p1,sizeof(left_p1))==0);
        assert(memcmp(&left_p2,&right_p2,sizeof(left_p2))==0);
        {
            uint32_t chain_strikes_this_tick=0U;
            for(i=0U;i<left.report.scene_event_count;++i) {
            const PotrebySceneEvent *event=&left.report.scene_events[i];
            assert(event->chain_length==0U ||
                (event->chain_length>=POTREBY_CHAOS_CHAIN_MIN &&
                 event->chain_length<=POTREBY_CHAOS_CHAIN_MAX));
            if(event->kind>=POTREBY_SCENE_EVENT_DASH &&
               event->kind<=POTREBY_SCENE_EVENT_SIDE_SWITCH) saw_move=1U;
            if(event->kind==POTREBY_SCENE_EVENT_ZONE_REBOUND) saw_zone=1U;
            if(event->kind==POTREBY_SCENE_EVENT_PROP_THROW) saw_throw=1U;
            if(event->kind==POTREBY_SCENE_EVENT_LUCKY_STRIKE) saw_lucky=1U;
            if(event->kind==POTREBY_SCENE_EVENT_CHAIN_STRIKE) {
                saw_chain=1U;
                ++chain_strikes_this_tick;
            }
            }
            if(chain_strikes_this_tick>=2U) saw_multihit=1U;
        }
    }
    assert(saw_move!=0U && saw_zone!=0U && saw_throw!=0U);
    assert(saw_lucky!=0U && saw_chain!=0U && saw_multihit!=0U);
    assert(left.match.props[0].object_id==1U && left.match.props[1].object_id==2U);
}

int main(void) {
    assert(strcmp(potreby_status_name(POTREBY_OK),"ok")==0);
    roster_test(); combat_guard_test(); range_and_round_test(); stale_handle_test();
    cinematic_chaos_test();
    puts("POTREBY_COMBAT_CORE: PASS");
    return 0;
}
