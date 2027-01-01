#include "dak/rift_warden/rift_warden.h"
#include <limits.h>
#include <stddef.h>
#include <string.h>
#define RW_Q16 DAK_RIFT_WARDEN_Q16_ONE
#define RW_PLAYER_SPEED 7200
#define RW_BOSS_SPEED 2850
#define RW_DODGE_DISTANCE (7 * RW_Q16)
#define RW_DODGE_TICKS 10U
#define RW_DODGE_COOLDOWN 38U
#define RW_PARRY_COST 38U
#define RW_BLOCK_COST 44U
#define RW_BLOCK_DRAIN 2U
#define RW_STAMINA_REGEN 5U
#define RW_POSTURE_MAX 1000U
#define RW_STAGGER_TICKS 84U
#define RW_VULNERABLE_TICKS 78U
#define RW_MAX_TELEGRAPH 40U
#define RW_MAX_ACTIVE 8U
#define RW_MAX_ATTACK_TICKS 36U
#define RW_MOVE_LIMIT 1000

typedef struct WeaponProfile {
 int32_t light_range, heavy_range;
 uint32_t light_damage, heavy_damage, light_cost, heavy_cost;
 uint32_t light_startup, heavy_startup, light_recovery, heavy_recovery;
 uint32_t light_posture, heavy_posture;
} WeaponProfile;
static const WeaponProfile kWeapons[] = {
 {0,0,0U,0U,0U,0U,0U,0U,0U,0U,0U,0U},
 {9*RW_Q16,11*RW_Q16,88U,162U,82U,168U,6U,12U,15U,24U,125U,230U},
 {9*RW_Q16,10*RW_Q16,118U,225U,112U,232U,9U,16U,20U,31U,185U,360U},
 {8*RW_Q16,9*RW_Q16,98U,208U,106U,220U,10U,17U,21U,33U,260U,430U},
 {13*RW_Q16,15*RW_Q16,82U,154U,88U,178U,7U,13U,17U,26U,110U,205U}
};
static int weapon_valid(uint32_t w) { return w >= 1U && w <= 4U; }
static int64_t abs64(int64_t v) { return v < 0 ? -v : v; }
static int64_t max_abs(int64_t x,int64_t y) { const int64_t a=abs64(x),b=abs64(y); return a>b?a:b; }
static int32_t clamp_position(int64_t v) {
 const int32_t lim=58*RW_Q16; if(v < -(int64_t)lim)return -lim; if(v>lim)return lim; return (int32_t)v;
}
static uint32_t clamp_u32(uint64_t v,uint32_t m) { return v>m?m:(uint32_t)v; }
static uint64_t distance_squared(int32_t ax,int32_t ay,int32_t bx,int32_t by) {
 const int64_t dx=(int64_t)bx-ax,dy=(int64_t)by-ay; return (uint64_t)(dx*dx+dy*dy);
}
static int within_range(int32_t ax,int32_t ay,int32_t bx,int32_t by,int32_t r) {
 const int64_t w=r; return distance_squared(ax,ay,bx,by)<=(uint64_t)(w*w);
}
static int facing_target(const DakRiftWardenState *s) {
 const int64_t dx=(int64_t)s->boss_x_q16-s->player_x_q16;
 const int64_t dy=(int64_t)s->boss_y_q16-s->player_y_q16;
 return dx*s->player_facing_x_q16+dy*s->player_facing_y_q16>0;
}
static void face_delta(int32_t dx,int32_t dy,int32_t *fx,int32_t *fy) {
 const int64_t d=max_abs(dx,dy); if(d==0)return;
 *fx=(int32_t)(((int64_t)dx*RW_Q16)/d); *fy=(int32_t)(((int64_t)dy*RW_Q16)/d);
}
static uint64_t mix64(uint64_t x) {
 x^=x>>30U; x*=UINT64_C(0xBF58476D1CE4E5B9); x^=x>>27U;
 x*=UINT64_C(0x94D049BB133111EB); x^=x>>31U; return x;
}
static uint32_t stage_for_hp(uint32_t hp) {
 if(hp>800U)return DAK_RIFT_WARDEN_GATEKEEPER;
 if(hp>400U)return DAK_RIFT_WARDEN_ASHEN_KNIGHT;
 return DAK_RIFT_WARDEN_RIFTBOUND;
}
static uint32_t boss_period(uint32_t stage) {
 static const uint32_t v[]={132U,106U,82U}; return v[stage<=2U?stage:2U];
}
static uint32_t telegraph_length(uint32_t stage) {
 static const uint32_t v[]={40U,32U,26U}; return v[stage<=2U?stage:2U];
}
static uint32_t choose_boss_attack(const DakRiftWardenState *s) {
 const uint64_t r=mix64(s->seed^(s->tick_index*UINT64_C(0x9E3779B97F4A7C15))^((uint64_t)s->boss_stage<<52U));
 const uint32_t n=s->boss_stage==DAK_RIFT_WARDEN_GATEKEEPER?3U:4U; return 1U+(uint32_t)(r%n);
}
static int32_t boss_attack_range(uint32_t k) {
 switch(k){case DAK_RIFT_WARDEN_ATTACK_SLASH:return 17*RW_Q16;
 case DAK_RIFT_WARDEN_ATTACK_OVERHEAD:return 14*RW_Q16;
 case DAK_RIFT_WARDEN_ATTACK_THRUST:return 25*RW_Q16;
 case DAK_RIFT_WARDEN_ATTACK_SWEEP:return 22*RW_Q16;default:return 0;}
}
static uint32_t boss_attack_damage(uint32_t k,uint32_t stage) {
 static const uint32_t d[]={0U,118U,176U,145U,154U}; return d[k<=4U?k:0U]+stage*22U;
}
static void update_boss_stage(DakRiftWardenState *s) {
 const uint32_t next=stage_for_hp(s->boss_hp);
 if(next!=s->boss_stage){s->boss_stage=next;
  if(s->boss_telegraph_ticks==0U&&s->boss_attack_active_ticks==0U){
   const uint32_t ready=boss_period(next)/3U;if(s->boss_cooldown_ticks>ready)s->boss_cooldown_ticks=ready;
  }}
}
static void add_boss_posture(DakRiftWardenState *s,uint32_t n) {
 s->boss_posture=clamp_u32((uint64_t)s->boss_posture+n,RW_POSTURE_MAX);
 if(s->boss_posture>=RW_POSTURE_MAX){s->boss_posture=0U;s->boss_stagger_ticks=RW_STAGGER_TICKS;
  s->boss_vulnerable_ticks=RW_VULNERABLE_TICKS;s->boss_attack_active_ticks=0U;
  s->boss_telegraph_ticks=0U;s->boss_attack_resolved=1U;}
}
static int state_valid(const DakRiftWardenState *s) {
 const int32_t lim=RW_Q16;
 if(s==NULL||s->struct_size!=(uint32_t)sizeof(*s)||s->abi_version!=DAK_RIFT_WARDEN_ABI_VERSION||
  s->outcome>DAK_RIFT_WARDEN_LOST||!weapon_valid(s->weapon)||s->boss_stage>DAK_RIFT_WARDEN_RIFTBOUND||
  s->boss_attack_kind>DAK_RIFT_WARDEN_ATTACK_SWEEP||s->boss_telegraph_ticks>RW_MAX_TELEGRAPH||
  s->boss_attack_active_ticks>RW_MAX_ACTIVE||s->boss_attack_resolved>1U||
  s->boss_vulnerable_ticks>RW_VULNERABLE_TICKS||s->boss_stagger_ticks>RW_STAGGER_TICKS||
  s->boss_cooldown_ticks>160U||s->player_attack_kind>DAK_RIFT_WARDEN_PLAYER_ATTACK_HEAVY||
  s->player_attack_phase>DAK_RIFT_WARDEN_ATTACK_PHASE_RECOVERY||s->player_attack_ticks>RW_MAX_ATTACK_TICKS||
  s->player_attack_hit>1U||s->dodge_ticks>RW_DODGE_TICKS||s->dodge_cooldown>RW_DODGE_COOLDOWN||
  s->stamina_regen_delay>60U||s->guard_break_ticks>60U||s->player_hp>1000U||
  s->player_stamina>1000U||s->boss_hp>1200U||s->boss_posture>RW_POSTURE_MAX||
  s->player_x_q16 < -DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||s->player_x_q16>DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||
  s->player_y_q16 < -DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||s->player_y_q16>DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||
  s->boss_x_q16 < -DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||s->boss_x_q16>DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||
  s->boss_y_q16 < -DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||s->boss_y_q16>DAK_RIFT_WARDEN_ARENA_RADIUS_Q16||
  abs64(s->player_facing_x_q16)>lim||abs64(s->player_facing_y_q16)>lim||
  abs64(s->boss_facing_x_q16)>lim||abs64(s->boss_facing_y_q16)>lim||
  (s->player_facing_x_q16==0&&s->player_facing_y_q16==0)||
  (s->boss_facing_x_q16==0&&s->boss_facing_y_q16==0)||s->last_hit_tick>s->tick_index)return 0;
 if((s->player_attack_phase==DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE)!=
    (s->player_attack_kind==DAK_RIFT_WARDEN_PLAYER_ATTACK_NONE))return 0;
 return s->boss_attack_active_ticks==0U||s->boss_attack_kind!=DAK_RIFT_WARDEN_ATTACK_NONE;
}
static uint32_t p_value(const WeaponProfile *p,uint32_t k,unsigned f) {
 const int h=k==DAK_RIFT_WARDEN_PLAYER_ATTACK_HEAVY;
 if(f==0U)return h?p->heavy_damage:p->light_damage;
 if(f==1U)return h?p->heavy_cost:p->light_cost;
 if(f==2U)return h?p->heavy_startup:p->light_startup;
 if(f==3U)return h?p->heavy_recovery:p->light_recovery;
 return h?p->heavy_posture:p->light_posture;
}
static int32_t p_range(const WeaponProfile *p,uint32_t k) {
 return k==DAK_RIFT_WARDEN_PLAYER_ATTACK_HEAVY?p->heavy_range:p->light_range;
}
static void move_player(DakRiftWardenState *s,const DakRiftWardenInput *in) {
 int64_t speed=RW_PLAYER_SPEED;
 if(s->player_attack_phase!=DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE)speed/=3;
 if((in->held&DAK_RIFT_WARDEN_BLOCK)!=0U)speed/=2;
 if(in->move_x!=0||in->move_y!=0)face_delta(in->move_x,in->move_y,&s->player_facing_x_q16,&s->player_facing_y_q16);
 s->player_x_q16=clamp_position((int64_t)s->player_x_q16+(int64_t)in->move_x*speed/RW_MOVE_LIMIT);
 s->player_y_q16=clamp_position((int64_t)s->player_y_q16+(int64_t)in->move_y*speed/RW_MOVE_LIMIT);
}
static void begin_dodge(DakRiftWardenState *s,const DakRiftWardenInput *in) {
 int32_t dx=s->player_facing_x_q16,dy=s->player_facing_y_q16; int64_t d;
 if(s->dodge_cooldown>0U||s->player_stamina<110U||s->guard_break_ticks>0U)return;
 if(in->move_x!=0||in->move_y!=0)face_delta(in->move_x,in->move_y,&dx,&dy);
 d=max_abs(dx,dy);if(d==0)return;
 s->player_stamina-=110U;s->stamina_regen_delay=28U;s->dodge_ticks=RW_DODGE_TICKS;s->dodge_cooldown=RW_DODGE_COOLDOWN;
 s->player_x_q16=clamp_position((int64_t)s->player_x_q16+(int64_t)dx*RW_DODGE_DISTANCE/d);
 s->player_y_q16=clamp_position((int64_t)s->player_y_q16+(int64_t)dy*RW_DODGE_DISTANCE/d);
 if(s->dodge_count<UINT32_MAX)++s->dodge_count;
}
static void begin_attack(DakRiftWardenState *s,uint32_t kind) {
 const WeaponProfile *p=&kWeapons[s->weapon];const uint32_t cost=p_value(p,kind,1U);
 if(s->player_attack_phase!=DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE||s->guard_break_ticks>0U||s->player_stamina<cost)return;
 s->player_stamina-=cost;s->stamina_regen_delay=30U;s->player_attack_kind=kind;
 s->player_attack_phase=DAK_RIFT_WARDEN_ATTACK_PHASE_WINDUP;s->player_attack_ticks=p_value(p,kind,2U);s->player_attack_hit=0U;
}
static void move_boss(DakRiftWardenState *s) {
 const int64_t dx=(int64_t)s->player_x_q16-s->boss_x_q16,dy=(int64_t)s->player_y_q16-s->boss_y_q16,d=max_abs(dx,dy);
 int64_t speed=RW_BOSS_SPEED;
 if(s->boss_stage==DAK_RIFT_WARDEN_ASHEN_KNIGHT)speed+=500;
 if(s->boss_stage==DAK_RIFT_WARDEN_RIFTBOUND)speed+=950;
 face_delta((int32_t)dx,(int32_t)dy,&s->boss_facing_x_q16,&s->boss_facing_y_q16);
 if(d<=12LL*RW_Q16||d==0)return;
 s->boss_x_q16=clamp_position((int64_t)s->boss_x_q16+dx*speed/d);
 s->boss_y_q16=clamp_position((int64_t)s->boss_y_q16+dy*speed/d);
}
static void resolve_player_hit(DakRiftWardenState *s) {
 const WeaponProfile *p=&kWeapons[s->weapon];const uint32_t k=s->player_attack_kind;
 const int32_t range=p_range(p,k);const int vulnerable=s->boss_vulnerable_ticks>0U||s->boss_stagger_ticks>0U;
 uint32_t damage=p_value(p,k,0U),posture=p_value(p,k,4U);
 if(!within_range(s->player_x_q16,s->player_y_q16,s->boss_x_q16,s->boss_y_q16,range)||!facing_target(s))return;
 if(!vulnerable){damage/=5U;posture/=2U;}if(damage==0U)damage=1U;
 if(damage>=s->boss_hp){s->boss_hp=0U;s->outcome=DAK_RIFT_WARDEN_WON;}else s->boss_hp-=damage;
 add_boss_posture(s,posture);if(s->landed_hits<UINT32_MAX)++s->landed_hits;
 if(s->combo<UINT32_MAX)++s->combo;update_boss_stage(s);
}
static void update_player_attack(DakRiftWardenState *s) {
 const WeaponProfile *p=&kWeapons[s->weapon];
 if(s->player_attack_phase==DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE)return;
 if(s->player_attack_phase==DAK_RIFT_WARDEN_ATTACK_PHASE_WINDUP){
  if(s->player_attack_ticks>0U)--s->player_attack_ticks;
  if(s->player_attack_ticks==0U){s->player_attack_phase=DAK_RIFT_WARDEN_ATTACK_PHASE_ACTIVE;
   s->player_attack_ticks=s->player_attack_kind==DAK_RIFT_WARDEN_PLAYER_ATTACK_HEAVY?5U:4U;}
 }
 if(s->player_attack_phase==DAK_RIFT_WARDEN_ATTACK_PHASE_ACTIVE){
  if(s->player_attack_hit==0U){resolve_player_hit(s);s->player_attack_hit=1U;}
  if(s->player_attack_ticks>0U)--s->player_attack_ticks;
  if(s->player_attack_ticks==0U){s->player_attack_phase=DAK_RIFT_WARDEN_ATTACK_PHASE_RECOVERY;
   s->player_attack_ticks=p_value(p,s->player_attack_kind,3U);}
 }else if(s->player_attack_phase==DAK_RIFT_WARDEN_ATTACK_PHASE_RECOVERY){
  if(s->player_attack_ticks>0U)--s->player_attack_ticks;
  if(s->player_attack_ticks==0U){s->player_attack_phase=DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE;
   s->player_attack_kind=DAK_RIFT_WARDEN_PLAYER_ATTACK_NONE;s->player_attack_hit=0U;}
 }
}
static int boss_attack_hits(const DakRiftWardenState *s) {
 const int32_t range=boss_attack_range(s->boss_attack_kind);const int64_t r=range;
 const uint64_t d2=distance_squared(s->boss_x_q16,s->boss_y_q16,s->player_x_q16,s->player_y_q16);
 const int64_t dx=(int64_t)s->player_x_q16-s->boss_x_q16,dy=(int64_t)s->player_y_q16-s->boss_y_q16;
 const int64_t dot=dx*s->boss_facing_x_q16+dy*s->boss_facing_y_q16;
 if(d2>(uint64_t)(r*r))return 0;
 if(s->boss_attack_kind==DAK_RIFT_WARDEN_ATTACK_OVERHEAD||s->boss_attack_kind==DAK_RIFT_WARDEN_ATTACK_SWEEP)return 1;
 return dot>0;
}
static void apply_player_damage(DakRiftWardenState *s,uint32_t d) {
 if(d>=s->player_hp)s->player_hp=0U;else s->player_hp-=d;
 s->last_hit_tick=s->tick_index;s->combo=0U;s->stamina_regen_delay=30U;
 if(s->player_hp==0U)s->outcome=DAK_RIFT_WARDEN_LOST;
}
static void resolve_boss_impact(DakRiftWardenState *s,const DakRiftWardenInput *in) {
 const int block=(in->held&DAK_RIFT_WARDEN_BLOCK)!=0U;
 const uint32_t base=boss_attack_damage(s->boss_attack_kind,s->boss_stage);uint32_t damage=base;
 if(s->dodge_ticks>0U||!boss_attack_hits(s)){s->boss_vulnerable_ticks=RW_VULNERABLE_TICKS;return;}
 if(block&&s->player_stamina>=RW_BLOCK_COST){
  s->player_stamina-=RW_BLOCK_COST;s->stamina_regen_delay=26U;damage=base/4U;s->boss_vulnerable_ticks=24U;
 }else{
  if(block){s->guard_break_ticks=28U;s->player_attack_phase=DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE;
   s->player_attack_kind=DAK_RIFT_WARDEN_PLAYER_ATTACK_NONE;s->player_attack_ticks=0U;s->player_attack_hit=0U;}
  s->boss_vulnerable_ticks=0U;
 }
 apply_player_damage(s,damage);
}
static int try_parry(DakRiftWardenState *s,const DakRiftWardenInput *in) {
 if((in->pressed&DAK_RIFT_WARDEN_PARRY)==0U||s->boss_attack_active_ticks<5U||
  s->player_stamina<RW_PARRY_COST||
  !within_range(s->player_x_q16,s->player_y_q16,s->boss_x_q16,s->boss_y_q16,28*RW_Q16))return 0;
 s->player_stamina-=RW_PARRY_COST;s->stamina_regen_delay=24U;
 if(s->parry_count<UINT32_MAX)++s->parry_count;
 add_boss_posture(s,420U);s->boss_vulnerable_ticks=RW_VULNERABLE_TICKS;
 s->boss_attack_active_ticks=0U;s->boss_attack_resolved=1U;s->boss_cooldown_ticks=boss_period(s->boss_stage)/2U;
 return 1;
}
static void update_boss(DakRiftWardenState *s,const DakRiftWardenInput *in) {
 if(s->boss_hp==0U||s->outcome!=DAK_RIFT_WARDEN_RUNNING)return;
 if(s->boss_vulnerable_ticks>0U)--s->boss_vulnerable_ticks;
 if(s->boss_stagger_ticks>0U){--s->boss_stagger_ticks;if(s->boss_stagger_ticks==0U)s->boss_vulnerable_ticks=0U;return;}
 if(s->boss_attack_active_ticks>0U){
  if(try_parry(s,in))return;
  if(s->boss_attack_active_ticks==4U&&s->boss_attack_resolved==0U){resolve_boss_impact(s,in);s->boss_attack_resolved=1U;}
  --s->boss_attack_active_ticks;
  if(s->boss_attack_active_ticks==0U){s->boss_cooldown_ticks=boss_period(s->boss_stage);
   s->boss_attack_kind=DAK_RIFT_WARDEN_ATTACK_NONE;s->boss_attack_resolved=0U;}
  return;
 }
 if(s->boss_telegraph_ticks>0U){--s->boss_telegraph_ticks;
  if(s->boss_telegraph_ticks==0U){s->boss_attack_active_ticks=RW_MAX_ACTIVE;s->boss_attack_resolved=0U;}return;}
 if(s->boss_cooldown_ticks>0U){--s->boss_cooldown_ticks;move_boss(s);return;}
 move_boss(s);s->boss_attack_kind=choose_boss_attack(s);s->boss_telegraph_ticks=telegraph_length(s->boss_stage);s->boss_attack_resolved=0U;
}
static void update_resources(DakRiftWardenState *s,const DakRiftWardenInput *in) {
 const int block=(in->held&DAK_RIFT_WARDEN_BLOCK)!=0U;
 if(s->dodge_ticks>0U)--s->dodge_ticks;if(s->dodge_cooldown>0U)--s->dodge_cooldown;
 if(s->guard_break_ticks>0U)--s->guard_break_ticks;
 if(s->stamina_regen_delay>0U)--s->stamina_regen_delay;
 else if(block&&s->player_stamina>0U)s->player_stamina=s->player_stamina>RW_BLOCK_DRAIN?s->player_stamina-RW_BLOCK_DRAIN:0U;
 else s->player_stamina=clamp_u32((uint64_t)s->player_stamina+RW_STAMINA_REGEN,1000U);
}
const char *dak_rift_warden_result_name(DakRiftWardenResult r) {
 switch(r){case DAK_RIFT_WARDEN_OK:return "ok";case DAK_RIFT_WARDEN_INVALID_ARGUMENT:return "invalid argument";
 case DAK_RIFT_WARDEN_ABI_MISMATCH:return "ABI mismatch";case DAK_RIFT_WARDEN_GAME_OVER:return "game over";
 case DAK_RIFT_WARDEN_BUSY:return "busy";case DAK_RIFT_WARDEN_NUMERIC_OVERFLOW:return "numeric overflow";default:return "unknown result";}
}
DakRiftWardenResult dak_rift_warden_state_init(DakRiftWardenState *s,DakRiftWardenWeapon w,uint64_t seed) {
 if(s==NULL||!weapon_valid((uint32_t)w))return DAK_RIFT_WARDEN_INVALID_ARGUMENT;
 memset(s,0,sizeof(*s));s->struct_size=(uint32_t)sizeof(*s);s->abi_version=DAK_RIFT_WARDEN_ABI_VERSION;
 s->outcome=DAK_RIFT_WARDEN_RUNNING;s->weapon=(uint32_t)w;s->boss_stage=DAK_RIFT_WARDEN_GATEKEEPER;
 s->boss_hp=DAK_RIFT_WARDEN_BOSS_HP_MAX;s->boss_cooldown_ticks=48U;
 s->player_hp=DAK_RIFT_WARDEN_PLAYER_HP_MAX;s->player_stamina=1000U;
 s->player_x_q16=-20*RW_Q16;s->player_facing_x_q16=RW_Q16;s->boss_x_q16=8*RW_Q16;s->boss_facing_x_q16=-RW_Q16;
 s->seed=seed==0U?UINT64_C(0xDA4F0510):seed;return DAK_RIFT_WARDEN_OK;
}
DakRiftWardenResult dak_rift_warden_set_weapon(DakRiftWardenState *s,DakRiftWardenWeapon w) {
 if(!state_valid(s)||!weapon_valid((uint32_t)w))return DAK_RIFT_WARDEN_INVALID_ARGUMENT;
 if(s->outcome!=DAK_RIFT_WARDEN_RUNNING)return DAK_RIFT_WARDEN_GAME_OVER;
 if(s->player_attack_phase!=DAK_RIFT_WARDEN_ATTACK_PHASE_IDLE)return DAK_RIFT_WARDEN_BUSY;
 s->weapon=(uint32_t)w;return DAK_RIFT_WARDEN_OK;
}
DakRiftWardenResult dak_rift_warden_step(DakRiftWardenState *s,const DakRiftWardenInput *in) {
 const uint32_t mask=DAK_RIFT_WARDEN_LIGHT_ATTACK|DAK_RIFT_WARDEN_HEAVY_ATTACK|DAK_RIFT_WARDEN_DODGE|DAK_RIFT_WARDEN_PARRY;
 if(!state_valid(s))return DAK_RIFT_WARDEN_ABI_MISMATCH;
 if(in==NULL||in->dt_ticks!=1U||in->reserved!=0U||(in->pressed&~mask)!=0U||
  (in->held&~(uint32_t)DAK_RIFT_WARDEN_BLOCK)!=0U||in->move_x < -RW_MOVE_LIMIT||in->move_x>RW_MOVE_LIMIT||
  in->move_y < -RW_MOVE_LIMIT||in->move_y>RW_MOVE_LIMIT)return DAK_RIFT_WARDEN_INVALID_ARGUMENT;
 if(s->outcome!=DAK_RIFT_WARDEN_RUNNING)return DAK_RIFT_WARDEN_GAME_OVER;
 if(s->tick_index==UINT64_MAX)return DAK_RIFT_WARDEN_NUMERIC_OVERFLOW;
 ++s->tick_index;update_boss_stage(s);update_resources(s,in);
 if((in->pressed&DAK_RIFT_WARDEN_DODGE)!=0U)begin_dodge(s,in);
 move_player(s,in);
 if((in->pressed&DAK_RIFT_WARDEN_LIGHT_ATTACK)!=0U)begin_attack(s,DAK_RIFT_WARDEN_PLAYER_ATTACK_LIGHT);
 else if((in->pressed&DAK_RIFT_WARDEN_HEAVY_ATTACK)!=0U)begin_attack(s,DAK_RIFT_WARDEN_PLAYER_ATTACK_HEAVY);
 update_boss(s,in);update_player_attack(s);
 if(s->outcome==DAK_RIFT_WARDEN_RUNNING){update_boss_stage(s);if(s->boss_hp==0U)s->outcome=DAK_RIFT_WARDEN_WON;}
 return state_valid(s)?DAK_RIFT_WARDEN_OK:DAK_RIFT_WARDEN_ABI_MISMATCH;
}
static uint64_t hash_mix(uint64_t hash,uint64_t value) {
 for(unsigned int i=0U;i<8U;++i){hash^=(uint8_t)(value&UINT64_C(0xFF));hash*=UINT64_C(1099511628211);value>>=8U;}return hash;
}
DakRiftWardenResult dak_rift_warden_state_digest(const DakRiftWardenState *s,uint64_t *out) {
 uint64_t h=UINT64_C(14695981039346656037);if(!state_valid(s)||out==NULL)return DAK_RIFT_WARDEN_INVALID_ARGUMENT;
#define RW_H(f) h=hash_mix(h,(uint64_t)s->f)
 RW_H(struct_size);RW_H(abi_version);RW_H(outcome);RW_H(weapon);RW_H(boss_stage);RW_H(boss_attack_kind);
 RW_H(boss_telegraph_ticks);RW_H(boss_attack_active_ticks);RW_H(boss_attack_resolved);RW_H(boss_vulnerable_ticks);
 RW_H(boss_stagger_ticks);RW_H(boss_cooldown_ticks);RW_H(player_attack_kind);RW_H(player_attack_phase);
 RW_H(player_attack_ticks);RW_H(player_attack_hit);RW_H(dodge_ticks);RW_H(dodge_cooldown);RW_H(stamina_regen_delay);
 RW_H(guard_break_ticks);RW_H(player_hp);RW_H(player_stamina);RW_H(boss_hp);RW_H(boss_posture);RW_H(landed_hits);
 RW_H(parry_count);RW_H(dodge_count);RW_H(combo);RW_H(player_x_q16);RW_H(player_y_q16);RW_H(player_facing_x_q16);
 RW_H(player_facing_y_q16);RW_H(boss_x_q16);RW_H(boss_y_q16);RW_H(boss_facing_x_q16);RW_H(boss_facing_y_q16);
 RW_H(seed);RW_H(tick_index);RW_H(last_hit_tick);
#undef RW_H
 *out=h;return DAK_RIFT_WARDEN_OK;
}
