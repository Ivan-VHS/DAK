#include "dak/rift_warden/rift_warden.h"
#include <stdint.h>
#include <stdio.h>
#define CHECK(c,m) do { if(!(c)){fprintf(stderr,"FAIL: %s (line %d)\n",m,__LINE__);return 1;} } while(0)
static void place_close(DakRiftWardenState*s,int32_t gap){
 s->player_x_q16=0;s->player_y_q16=0;s->player_facing_x_q16=DAK_RIFT_WARDEN_Q16_ONE;s->player_facing_y_q16=0;
 s->boss_x_q16=gap*DAK_RIFT_WARDEN_Q16_ONE;s->boss_y_q16=0;s->boss_facing_x_q16=-DAK_RIFT_WARDEN_Q16_ONE;s->boss_facing_y_q16=0;
}
static int test_determinism(void){
 DakRiftWardenState a,b;DakRiftWardenInput in={0U,0U,0,0,1U,0U};uint64_t ah=0,bh=0;
 CHECK(dak_rift_warden_state_init(&a,DAK_RIFT_WARDEN_SWORD,0xC0FFEEU)==DAK_RIFT_WARDEN_OK,"init a");
 CHECK(dak_rift_warden_state_init(&b,DAK_RIFT_WARDEN_SWORD,0xC0FFEEU)==DAK_RIFT_WARDEN_OK,"init b");
 for(uint32_t t=0;t<2400U;++t){
  in.pressed=0U;in.held=0U;in.move_x=(t%160U<80U)?750:-750;in.move_y=(t%220U<110U)?300:-300;
  if(t%47U==0U)in.pressed|=DAK_RIFT_WARDEN_LIGHT_ATTACK;
  if(t%181U==0U)in.pressed|=DAK_RIFT_WARDEN_DODGE;
  if(t%113U<16U)in.held|=DAK_RIFT_WARDEN_BLOCK;
  if(t%97U==0U)in.pressed|=DAK_RIFT_WARDEN_PARRY;
  if(a.outcome!=DAK_RIFT_WARDEN_RUNNING)break;
  CHECK(dak_rift_warden_step(&a,&in)==DAK_RIFT_WARDEN_OK,"step a");
  CHECK(dak_rift_warden_step(&b,&in)==DAK_RIFT_WARDEN_OK,"step b");
  CHECK(dak_rift_warden_state_digest(&a,&ah)==DAK_RIFT_WARDEN_OK,"digest a");
  CHECK(dak_rift_warden_state_digest(&b,&bh)==DAK_RIFT_WARDEN_OK,"digest b");
  CHECK(ah==bh,"same seed and input remain deterministic");
  CHECK(a.player_hp<=1000U&&a.player_stamina<=1000U&&a.boss_hp<=1200U,"bounded resources");
 }
 return 0;
}
static int test_weapons(void){
 DakRiftWardenState sword,axe;DakRiftWardenInput in={DAK_RIFT_WARDEN_LIGHT_ATTACK,0U,0,0,1U,0U};
 CHECK(dak_rift_warden_state_init(&sword,DAK_RIFT_WARDEN_SWORD,7U)==DAK_RIFT_WARDEN_OK,"sword init");
 CHECK(dak_rift_warden_state_init(&axe,DAK_RIFT_WARDEN_SWORD,7U)==DAK_RIFT_WARDEN_OK,"axe init");
 CHECK(dak_rift_warden_set_weapon(&axe,DAK_RIFT_WARDEN_AXE)==DAK_RIFT_WARDEN_OK,"equip axe");
 CHECK(dak_rift_warden_step(&sword,&in)==DAK_RIFT_WARDEN_OK,"sword attack");
 CHECK(dak_rift_warden_step(&axe,&in)==DAK_RIFT_WARDEN_OK,"axe attack");
 CHECK(sword.player_stamina>axe.player_stamina,"axe trades stamina for impact");
 CHECK(dak_rift_warden_set_weapon(&sword,DAK_RIFT_WARDEN_MACE)==DAK_RIFT_WARDEN_BUSY,"no weapon swap mid-swing");
 return 0;
}
static int test_parry(void){
 DakRiftWardenState s;DakRiftWardenInput in={DAK_RIFT_WARDEN_PARRY,0U,0,0,1U,0U};
 CHECK(dak_rift_warden_state_init(&s,DAK_RIFT_WARDEN_SWORD,11U)==DAK_RIFT_WARDEN_OK,"parry init");
 place_close(&s,8);s.boss_attack_kind=DAK_RIFT_WARDEN_ATTACK_SLASH;s.boss_attack_active_ticks=8U;
 CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_OK,"parry input");
 CHECK(s.parry_count==1U&&s.player_hp==1000U&&s.boss_vulnerable_ticks>0U,"timed parry opens boss");
 in.pressed=DAK_RIFT_WARDEN_LIGHT_ATTACK;
 for(uint32_t t=0;t<14U;++t){if(t>0U)in.pressed=0U;CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_OK,"counter step");}
 CHECK(s.landed_hits>0U&&s.boss_hp<1200U,"counter damages Warden");
 return 0;
}
static int test_block_and_hit(void){
 DakRiftWardenState hit,block;DakRiftWardenInput in={0U,0U,0,0,1U,0U};
 CHECK(dak_rift_warden_state_init(&hit,DAK_RIFT_WARDEN_SWORD,13U)==DAK_RIFT_WARDEN_OK,"hit init");
 place_close(&hit,8);hit.boss_attack_kind=DAK_RIFT_WARDEN_ATTACK_OVERHEAD;hit.boss_attack_active_ticks=4U;
 CHECK(dak_rift_warden_step(&hit,&in)==DAK_RIFT_WARDEN_OK,"unblocked hit");
 CHECK(hit.player_hp<1000U&&hit.boss_vulnerable_ticks==0U,"taking hit grants no counter");
 CHECK(dak_rift_warden_state_init(&block,DAK_RIFT_WARDEN_SWORD,13U)==DAK_RIFT_WARDEN_OK,"block init");
 place_close(&block,8);block.boss_attack_kind=DAK_RIFT_WARDEN_ATTACK_OVERHEAD;block.boss_attack_active_ticks=4U;
 in.held=DAK_RIFT_WARDEN_BLOCK;
 CHECK(dak_rift_warden_step(&block,&in)==DAK_RIFT_WARDEN_OK,"blocked hit");
 CHECK(block.player_hp>hit.player_hp&&block.player_hp<1000U,"guard reduces damage");
 CHECK(block.player_stamina<1000U,"guard costs stamina");
 return 0;
}
static int test_dodge(void){
 DakRiftWardenState s;DakRiftWardenInput in={DAK_RIFT_WARDEN_DODGE,0U,-1000,0,1U,0U};
 CHECK(dak_rift_warden_state_init(&s,DAK_RIFT_WARDEN_SWORD,17U)==DAK_RIFT_WARDEN_OK,"dodge init");
 place_close(&s,14);s.boss_attack_kind=DAK_RIFT_WARDEN_ATTACK_SLASH;s.boss_attack_active_ticks=4U;
 CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_OK,"roll input");
 CHECK(s.player_hp==1000U&&s.dodge_count==1U&&s.boss_vulnerable_ticks>0U,"roll avoids slash and opens counter");
 return 0;
}
static int test_telegraph_stages(void){
 DakRiftWardenState s;DakRiftWardenInput in={0U,0U,0,0,1U,0U};
 CHECK(dak_rift_warden_state_init(&s,DAK_RIFT_WARDEN_SWORD,19U)==DAK_RIFT_WARDEN_OK,"telegraph init");
 s.boss_cooldown_ticks=1U;CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_OK,"cooldown");
 CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_OK,"warning start");
 CHECK(s.boss_telegraph_ticks==40U&&s.boss_attack_kind!=DAK_RIFT_WARDEN_ATTACK_NONE,"attack warning");
 s.boss_hp=780U;CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_OK,"stage two");
 CHECK(s.boss_stage==DAK_RIFT_WARDEN_ASHEN_KNIGHT,"Ashen Knight threshold");
 s.boss_hp=390U;CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_OK,"stage three");
 CHECK(s.boss_stage==DAK_RIFT_WARDEN_RIFTBOUND,"Riftbound threshold");
 return 0;
}
static int test_input_contract(void){
 DakRiftWardenState s;DakRiftWardenInput in={0U,0U,0,0,2U,0U};
 CHECK(dak_rift_warden_state_init(&s,DAK_RIFT_WARDEN_SWORD,23U)==DAK_RIFT_WARDEN_OK,"contract init");
 CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_INVALID_ARGUMENT,"multi tick refused");
 in.dt_ticks=1U;in.pressed=UINT32_C(1)<<9U;
 CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_INVALID_ARGUMENT,"unknown flag refused");
 in.pressed=0U;in.move_x=1001;
 CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_INVALID_ARGUMENT,"bad axis refused");
 in.move_x=0;s.abi_version++;
 CHECK(dak_rift_warden_step(&s,&in)==DAK_RIFT_WARDEN_ABI_MISMATCH,"ABI mismatch refused");
 return 0;
}
int main(void){
 CHECK(sizeof(DakRiftWardenInput)==20U,"input ABI layout");
 CHECK(sizeof(DakRiftWardenState)==168U,"state ABI layout");
 CHECK(test_determinism()==0,"deterministic simulation");
 CHECK(test_weapons()==0,"weapon profiles");
 CHECK(test_parry()==0,"parry and counter");
 CHECK(test_block_and_hit()==0,"guard and impact");
 CHECK(test_dodge()==0,"dodge");
 CHECK(test_telegraph_stages()==0,"boss stages");
 CHECK(test_input_contract()==0,"input contract");
 puts("RIFT WARDEN melee core passed: weapons, parry, dodge, guard and three boss stages.");
 return 0;
}
