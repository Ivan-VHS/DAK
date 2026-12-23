#include "potreby/hyr_ai.h"
#include "reaper/hope_you_rise_combat.h"
#include <string.h>

#define HYR_MARGIN_PX 20
#define HYR_ATTACK_RANGE_PX 72
#define HYR_SPECIAL_RANGE_PX 96

static uint64_t match_generation(const PotrebyMatch *m) {
    return m->seed != 0U ? m->seed : POTREBY_DEFAULT_SEED;
}
static int match_valid_for_hyr(const PotrebyMatch *m) {
    uint32_t i;
    if (m == NULL || m->magic != POTREBY_MATCH_MAGIC ||
        m->arena_width_px < POTREBY_MIN_ARENA_WIDTH_PX ||
        m->arena_width_px > POTREBY_MAX_ARENA_WIDTH_PX) return 0;
    for (i = 0U; i < POTREBY_FIGHTER_COUNT; ++i) {
        const PotrebyFighter *f = &m->fighters[i];
        if (f->definition == NULL || f->definition->max_health == 0U ||
            f->health > f->definition->max_health || f->x_px < 0 ||
            f->x_px > (int32_t)m->arena_width_px ||
            (f->facing != 1 && f->facing != -1)) return 0;
    }
    return 1;
}
static int to_q16(int32_t px, int32_t *out) {
    int64_t v;
    if (out == NULL || px < 0) return 0;
    v = (int64_t)px * (int64_t)POTREBY_HYR_Q16_PER_PIXEL;
    if (v > (int64_t)REAPER_HYR_WORLD_LIMIT_Q16) return 0;
    *out = (int32_t)v;
    return 1;
}
static uint16_t remaining_ticks(const PotrebyFighter *f) {
    const PotrebyMoveDefinition *m;
    uint16_t total;
    if (f == NULL || f->definition == NULL || f->current_move >= POTREBY_MOVE_COUNT) return 0U;
    m = &f->definition->moves[f->current_move];
    switch (f->state) {
        case POTREBY_STATE_STARTUP: total = m->startup_frames; break;
        case POTREBY_STATE_ACTIVE: total = m->active_frames; break;
        case POTREBY_STATE_RECOVERY: total = m->recovery_frames; break;
        default: return 0U;
    }
    return f->state_frames < total ? (uint16_t)(total - f->state_frames) : 0U;
}
static ReaperHyrObservedMove observe_move(const PotrebyFighter *self, const PotrebyFighter *target) {
    uint16_t dirs, away;
    if ((target->held_buttons & POTREBY_BUTTON_GUARD) != 0U) return REAPER_HYR_OBSERVED_BLOCK;
    if (target->state == POTREBY_STATE_STARTUP || target->state == POTREBY_STATE_ACTIVE ||
        target->state == POTREBY_STATE_RECOVERY) return REAPER_HYR_OBSERVED_ATTACK;
    dirs = (uint16_t)(target->held_buttons & (POTREBY_BUTTON_LEFT | POTREBY_BUTTON_RIGHT));
    if (dirs == 0U) return REAPER_HYR_OBSERVED_UNKNOWN;
    away = target->x_px > self->x_px ? (uint16_t)POTREBY_BUTTON_RIGHT : (uint16_t)POTREBY_BUTTON_LEFT;
    if ((dirs & away) != 0U) return REAPER_HYR_OBSERVED_BACKSTEP;
    return (dirs & POTREBY_BUTTON_LEFT) != 0U
        ? REAPER_HYR_OBSERVED_DODGE_LEFT : REAPER_HYR_OBSERVED_DODGE_RIGHT;
}
static void memory_to_hyr(const PotrebyHyrAiMemory *s, ReaperHyrCombatMemory *d) {
    d->repeated_backstep=s->repeated_backstep; d->repeated_dodge_left=s->repeated_dodge_left;
    d->repeated_dodge_right=s->repeated_dodge_right; d->repeated_block=s->repeated_block;
    d->repeated_attack=s->repeated_attack; d->last_observed_move=s->last_observed_move;
}
static void memory_from_hyr(const ReaperHyrCombatMemory *s, PotrebyHyrAiMemory *d) {
    d->repeated_backstep=s->repeated_backstep; d->repeated_dodge_left=s->repeated_dodge_left;
    d->repeated_dodge_right=s->repeated_dodge_right; d->repeated_block=s->repeated_block;
    d->repeated_attack=s->repeated_attack; d->last_observed_move=s->last_observed_move;
}
static int build_frame(const PotrebyMatch *m, const PotrebyHyrAiAgent *agent, ReaperHyrCombatFrame *f) {
    const PotrebyFighter *self=&m->fighters[agent->player_index];
    const PotrebyFighter *target=&m->fighters[1U-agent->player_index];
    int32_t sx, tx;
    uint32_t hp;
    uint16_t threat=0U;
    if (!to_q16(self->x_px,&sx) || !to_q16(target->x_px,&tx) ||
        (uint64_t)m->arena_width_px*(uint64_t)POTREBY_HYR_Q16_PER_PIXEL >
            (uint64_t)REAPER_HYR_WORLD_LIMIT_Q16) return 0;
    memset(f,0,sizeof(*f));
    f->world_generation=match_generation(m); f->tick=m->step_index;
    f->self.slot=agent->player_index; f->self.generation=1U;
    f->target.slot=1U-agent->player_index; f->target.generation=1U;
    f->self_position.x_q16=sx; f->target_position.x_q16=tx;
    f->self_facing.x_q16=self->facing>0 ? REAPER_HYR_Q16_ONE : -REAPER_HYR_Q16_ONE;
    f->preferred_attack_range_q16=(uint32_t)(HYR_ATTACK_RANGE_PX*POTREBY_HYR_Q16_PER_PIXEL);
    f->ability_range_q16=(uint32_t)(HYR_SPECIAL_RANGE_PX*POTREBY_HYR_Q16_PER_PIXEL);
    hp=((uint32_t)self->health*1000U)/self->definition->max_health;
    f->health_permille=(uint16_t)(hp>1000U?1000U:hp);
    /* Virtual policy availability only: Potreby v1 has no stamina/super meter. */
    f->stamina_permille=1000U; f->special_permille=1000U; f->ability_cost_permille=1000U;
    f->ability_cooldown_ticks=self->current_move==POTREBY_MOVE_SPECIAL ? remaining_ticks(self) : 0U;
    f->target_recovery_ticks=target->state==POTREBY_STATE_RECOVERY ? remaining_ticks(target) : 0U;
    f->target_guarding=(target->held_buttons&POTREBY_BUTTON_GUARD)!=0U?1U:0U;
    f->target_vulnerable=(target->state==POTREBY_STATE_IDLE || target->state==POTREBY_STATE_RECOVERY) &&
        f->target_guarding==0U?1U:0U;
    if (target->state==POTREBY_STATE_STARTUP) {
        threat=remaining_ticks(target); if (threat==0U) threat=1U;
        f->incoming_threat=REAPER_HYR_THREAT_MID;
    } else if (target->state==POTREBY_STATE_ACTIVE) {
        threat=1U; f->incoming_threat=REAPER_HYR_THREAT_MID;
    }
    f->threat_ticks_to_impact=threat; f->target_visible=1U; f->line_of_sight=1U;
    f->space_left=self->x_px>HYR_MARGIN_PX?1U:0U;
    f->space_right=self->x_px<(int32_t)m->arena_width_px-HYR_MARGIN_PX?1U:0U;
    f->space_back=self->facing>0?f->space_left:f->space_right;
    f->space_forward=self->facing>0?f->space_right:f->space_left;
    /* Dodge is directional movement only; no invulnerability frames are implied. */
    f->can_dodge=(uint8_t)(self->state==POTREBY_STATE_IDLE &&
        (f->space_left!=0U || f->space_right!=0U));
    f->can_slide=0U; f->can_block=self->state==POTREBY_STATE_IDLE?1U:0U;
    f->style=(ReaperHyrStyle)agent->style;
    return 1;
}
static PotrebyHyrAiAction action_map(ReaperHyrAction a) {
    switch (a) {
        case REAPER_HYR_ACTION_WAIT:return POTREBY_HYR_AI_ACTION_WAIT;
        case REAPER_HYR_ACTION_APPROACH:return POTREBY_HYR_AI_ACTION_APPROACH;
        case REAPER_HYR_ACTION_STRAFE_LEFT:return POTREBY_HYR_AI_ACTION_STRAFE_LEFT;
        case REAPER_HYR_ACTION_STRAFE_RIGHT:return POTREBY_HYR_AI_ACTION_STRAFE_RIGHT;
        case REAPER_HYR_ACTION_BACKSTEP:return POTREBY_HYR_AI_ACTION_BACKSTEP;
        case REAPER_HYR_ACTION_SLIDE:return POTREBY_HYR_AI_ACTION_SLIDE;
        case REAPER_HYR_ACTION_DODGE_LEFT:return POTREBY_HYR_AI_ACTION_DODGE_LEFT;
        case REAPER_HYR_ACTION_DODGE_RIGHT:return POTREBY_HYR_AI_ACTION_DODGE_RIGHT;
        case REAPER_HYR_ACTION_BLOCK:return POTREBY_HYR_AI_ACTION_BLOCK;
        case REAPER_HYR_ACTION_FEINT:return POTREBY_HYR_AI_ACTION_FEINT;
        case REAPER_HYR_ACTION_ATTACK_LIGHT:return POTREBY_HYR_AI_ACTION_ATTACK_LIGHT;
        case REAPER_HYR_ACTION_ATTACK_HEAVY:return POTREBY_HYR_AI_ACTION_ATTACK_HEAVY;
        case REAPER_HYR_ACTION_ABILITY:return POTREBY_HYR_AI_ACTION_ABILITY;
        default:return POTREBY_HYR_AI_ACTION_WAIT;
    }
}
static PotrebyHyrAiReason reason_map(ReaperHyrDecisionReason r) {
    switch (r) {
        case REAPER_HYR_REASON_NO_THREAT:return POTREBY_HYR_AI_REASON_NO_THREAT;
        case REAPER_HYR_REASON_EVADE_TELEGRAPH:return POTREBY_HYR_AI_REASON_EVADE_TELEGRAPH;
        case REAPER_HYR_REASON_COUNTER_RECOVERY:return POTREBY_HYR_AI_REASON_COUNTER_RECOVERY;
        case REAPER_HYR_REASON_CLOSE_DISTANCE:return POTREBY_HYR_AI_REASON_CLOSE_DISTANCE;
        case REAPER_HYR_REASON_RESOURCE_PRESERVATION:return POTREBY_HYR_AI_REASON_RESOURCE_PRESERVATION;
        case REAPER_HYR_REASON_ANTI_REPEAT:return POTREBY_HYR_AI_REASON_ANTI_REPEAT;
        case REAPER_HYR_REASON_ALLY_CLEARANCE:return POTREBY_HYR_AI_REASON_ALLY_CLEARANCE;
        case REAPER_HYR_REASON_NO_LINE_OF_SIGHT:return POTREBY_HYR_AI_REASON_NO_LINE_OF_SIGHT;
        case REAPER_HYR_REASON_DEFEATED:return POTREBY_HYR_AI_REASON_DEFEATED;
        default:return POTREBY_HYR_AI_REASON_NO_SAFE_ACTION;
    }
}
static uint16_t button_map(ReaperHyrAction a,int16_t facing) {
    const uint16_t toward=facing>0?(uint16_t)POTREBY_BUTTON_RIGHT:(uint16_t)POTREBY_BUTTON_LEFT;
    const uint16_t away=facing>0?(uint16_t)POTREBY_BUTTON_LEFT:(uint16_t)POTREBY_BUTTON_RIGHT;
    switch (a) {
        case REAPER_HYR_ACTION_APPROACH:
        case REAPER_HYR_ACTION_SLIDE:return toward;
        case REAPER_HYR_ACTION_BACKSTEP:return away;
        case REAPER_HYR_ACTION_STRAFE_LEFT:
        case REAPER_HYR_ACTION_DODGE_LEFT:return (uint16_t)POTREBY_BUTTON_LEFT;
        case REAPER_HYR_ACTION_STRAFE_RIGHT:
        case REAPER_HYR_ACTION_DODGE_RIGHT:return (uint16_t)POTREBY_BUTTON_RIGHT;
        case REAPER_HYR_ACTION_BLOCK:return (uint16_t)POTREBY_BUTTON_GUARD;
        case REAPER_HYR_ACTION_ATTACK_LIGHT:return (uint16_t)POTREBY_BUTTON_LIGHT;
        case REAPER_HYR_ACTION_ATTACK_HEAVY:return (uint16_t)POTREBY_BUTTON_HEAVY;
        case REAPER_HYR_ACTION_ABILITY:return (uint16_t)POTREBY_BUTTON_SPECIAL;
        default:return 0U; /* Wait and Feint have no separate button/state in v1. */
    }
}
PotrebyHyrAiStatus potreby_hyr_ai_init(PotrebyHyrAiAgent *a,uint8_t player,PotrebyHyrAiStyle style) {
    if (a==NULL || player>=POTREBY_FIGHTER_COUNT ||
        (unsigned int)style>=(unsigned int)POTREBY_HYR_AI_STYLE_COUNT)
        return POTREBY_HYR_AI_INVALID_ARGUMENT;
    memset(a,0,sizeof(*a)); a->player_index=player; a->style=(uint8_t)style; a->initialized=1U;
    return POTREBY_HYR_AI_OK;
}
PotrebyHyrAiStatus potreby_hyr_ai_reset(PotrebyHyrAiAgent *a,uint64_t generation) {
    if (a==NULL || a->initialized!=1U || a->player_index>=POTREBY_FIGHTER_COUNT ||
        a->style>=(uint8_t)POTREBY_HYR_AI_STYLE_COUNT) return POTREBY_HYR_AI_INVALID_ARGUMENT;
    memset(&a->memory,0,sizeof(a->memory)); a->world_generation=generation;
    a->last_decision_step=0U; a->has_decision=0U;
    return POTREBY_HYR_AI_OK;
}
PotrebyHyrAiStatus potreby_hyr_ai_decide(const PotrebyMatch *m,
    PotrebyHyrAiAgent *a,PotrebyHyrAiDecision *out) {
    PotrebyHyrAiAgent next;
    ReaperHyrCombatFrame frame;
    ReaperHyrCombatMemory mem;
    ReaperHyrDecision policy;
    ReaperHyrStatus ps;
    PotrebyHyrAiDecision result;
    uint64_t generation;
    if (m==NULL || a==NULL || out==NULL || a->initialized!=1U ||
        a->player_index>=POTREBY_FIGHTER_COUNT || a->style>=(uint8_t)POTREBY_HYR_AI_STYLE_COUNT ||
        !match_valid_for_hyr(m)) return POTREBY_HYR_AI_INVALID_ARGUMENT;
    if (m->state!=POTREBY_ROUND_FIGHTING) return POTREBY_HYR_AI_MATCH_FINISHED;
    generation=match_generation(m);
    if (a->world_generation!=0U && a->world_generation!=generation) return POTREBY_HYR_AI_STALE_MATCH;
    if (a->has_decision!=0U) {
        if (m->step_index==a->last_decision_step) return POTREBY_HYR_AI_DUPLICATE_STEP;
        if (m->step_index<a->last_decision_step) return POTREBY_HYR_AI_STALE_STEP;
    }
    if (!build_frame(m,a,&frame)) return POTREBY_HYR_AI_INVALID_ARGUMENT;
    next=*a; if (next.world_generation==0U) next.world_generation=generation;
    memory_to_hyr(&next.memory,&mem);
    memset(&result,0,sizeof(result)); result.input_status=POTREBY_OK; result.evaluated_step=m->step_index;
    if (m->hitstop_remaining!=0U) {
        result.action=POTREBY_HYR_AI_ACTION_WAIT;
        result.reason=POTREBY_HYR_AI_REASON_NO_SAFE_ACTION;
    } else {
        const PotrebyFighter *self=&m->fighters[next.player_index];
        const PotrebyFighter *target=&m->fighters[1U-next.player_index];
        if (reaper_hyr_memory_observe(&mem,observe_move(self,target))!=REAPER_HYR_OK)
            return POTREBY_HYR_AI_POLICY_ERROR;
        ps=reaper_hyr_combat_decide(&frame,&mem,&policy);
        if (ps!=REAPER_HYR_OK) return POTREBY_HYR_AI_POLICY_ERROR;
        memory_from_hyr(&mem,&next.memory);
        result.action=action_map(policy.action); result.reason=reason_map(policy.reason);
        result.utility_score=policy.utility_score; result.confidence_permille=policy.confidence_permille;
        result.distance_q16=policy.distance_q16; result.buttons=button_map(policy.action,self->facing);
    }
    if ((result.buttons&(uint16_t)~POTREBY_HYR_AI_BUTTON_MASK)!=0U) return POTREBY_HYR_AI_POLICY_ERROR;
    next.last_decision_step=m->step_index; next.has_decision=1U;
    *a=next; *out=result; return POTREBY_HYR_AI_OK;
}
PotrebyHyrAiStatus potreby_hyr_ai_submit(PotrebyMatch *m,PotrebyHyrAiAgent *a,
    uint64_t sequence,PotrebyHyrAiDecision *out) {
    PotrebyHyrAiAgent candidate;
    PotrebyHyrAiDecision result;
    PotrebyHyrAiStatus status;
    PotrebyStatus input_status;
    if (m==NULL || a==NULL || out==NULL || sequence==0U) return POTREBY_HYR_AI_INVALID_ARGUMENT;
    candidate=*a;
    status=potreby_hyr_ai_decide(m,&candidate,&result);
    if (status!=POTREBY_HYR_AI_OK) return status;
    input_status=potreby_match_submit_input(m,candidate.player_index,sequence,result.buttons);
    result.input_status=input_status; *out=result;
    if (input_status!=POTREBY_OK) return POTREBY_HYR_AI_INPUT_REJECTED;
    *a=candidate; return POTREBY_HYR_AI_OK;
}
const char *potreby_hyr_ai_status_name(PotrebyHyrAiStatus s) {
    switch (s) {
        case POTREBY_HYR_AI_OK:return "ok";
        case POTREBY_HYR_AI_INVALID_ARGUMENT:return "invalid argument";
        case POTREBY_HYR_AI_MATCH_FINISHED:return "match finished";
        case POTREBY_HYR_AI_DUPLICATE_STEP:return "duplicate simulation step";
        case POTREBY_HYR_AI_STALE_STEP:return "stale simulation step";
        case POTREBY_HYR_AI_STALE_MATCH:return "agent belongs to another match";
        case POTREBY_HYR_AI_POLICY_ERROR:return "HopeYouRise policy rejected the frame";
        case POTREBY_HYR_AI_INPUT_REJECTED:return "Potreby input queue rejected the decision";
        default:return "unknown HopeYouRise adapter status";
    }
}
