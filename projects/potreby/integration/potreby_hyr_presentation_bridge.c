#include "potreby/hyr_presentation_bridge.h"

#include <string.h>

#define POTREBY_HYR_BRIDGE_MAGIC UINT32_C(0x50485952)

static int fighter_snapshot_valid(const PotrebyFighterSnapshot *fighter) {
    if (fighter == NULL || fighter->max_health == 0U ||
        fighter->health > fighter->max_health ||
        (fighter->facing != 1 && fighter->facing != -1) ||
        (unsigned int)fighter->state > (unsigned int)POTREBY_STATE_KO ||
        fighter->is_guarding > 1U || fighter->is_moving > 1U) {
        return 0;
    }

    if ((fighter->state == POTREBY_STATE_STARTUP ||
         fighter->state == POTREBY_STATE_ACTIVE ||
         fighter->state == POTREBY_STATE_RECOVERY) &&
        fighter->current_move >= POTREBY_MOVE_COUNT) {
        return 0;
    }

    return 1;
}

static int match_snapshot_valid(const PotrebyMatchSnapshot *snapshot) {
    uint8_t index;

    if (snapshot == NULL ||
        (unsigned int)snapshot->state > (unsigned int)POTREBY_MATCH_OVER ||
        (unsigned int)snapshot->result > (unsigned int)POTREBY_RESULT_DRAW) {
        return 0;
    }

    for (index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        if (!fighter_snapshot_valid(&snapshot->fighters[index])) {
            return 0;
        }
    }

    return 1;
}

static PotrebyHyrStatus validate_assets(const PotrebyHyrFighterAssets *assets) {
    uint32_t clip_index;

    if (assets == NULL || assets->reserved != 0U ||
        assets->scale_x_q16 <= 0 || assets->scale_y_q16 <= 0 ||
        assets->scale_x_q16 > HYR_PRESENTATION_MAX_SCALE_Q16 ||
        assets->scale_y_q16 > HYR_PRESENTATION_MAX_SCALE_Q16) {
        return POTREBY_HYR_INVALID_ASSET;
    }

    for (clip_index = 0U; clip_index < POTREBY_HYR_PRESENTATION_MOTION_COUNT; ++clip_index) {
        const HyrPresentationClip *clip = &assets->clips[clip_index];
        HyrPresentationResult result;
        uint16_t frame_index;

        result = hyr_presentation_clip_validate(&assets->atlas, clip);
        if (result != HYR_PRESENTATION_OK) {
            return POTREBY_HYR_INVALID_ASSET;
        }

        for (frame_index = 0U; frame_index < clip->frame_count; ++frame_index) {
            if (clip->frames[frame_index].event_flags != 0U) {
                return POTREBY_HYR_INVALID_ASSET;
            }
        }
    }

    return POTREBY_HYR_OK;
}

static int bridge_valid(const PotrebyHyrPresentationBridge *bridge) {
    uint8_t index;

    if (bridge == NULL || bridge->magic != POTREBY_HYR_BRIDGE_MAGIC ||
        bridge->reserved != 0U) {
        return 0;
    }

    for (index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyHyrTrack *track = &bridge->tracks[index];

        if (track->initialized != 1U || track->reserved != 0U ||
            track->motion >= POTREBY_HYR_PRESENTATION_MOTION_COUNT ||
            track->player.reserved[0] != 0U ||
            track->player.reserved[1] != 0U ||
            track->player.reserved[2] != 0U) {
            return 0;
        }
    }

    return 1;
}

PotrebyHyrMotion potreby_hyr_presentation_motion_for_fighter(
    const PotrebyFighterSnapshot *fighter) {
    if (!fighter_snapshot_valid(fighter)) {
        return POTREBY_HYR_MOTION_INVALID;
    }

    if (fighter->state == POTREBY_STATE_KO ||
        fighter->state == POTREBY_STATE_HITSTUN) {
        return POTREBY_HYR_MOTION_HIT_REACTION;
    }

    if (fighter->state == POTREBY_STATE_BLOCKSTUN) {
        return POTREBY_HYR_MOTION_GUARD;
    }

    if (fighter->state == POTREBY_STATE_STARTUP ||
        fighter->state == POTREBY_STATE_ACTIVE ||
        fighter->state == POTREBY_STATE_RECOVERY) {
        switch ((PotrebyMoveKind)fighter->current_move) {
            case POTREBY_MOVE_LIGHT:
                return POTREBY_HYR_MOTION_ATTACK_LIGHT;
            case POTREBY_MOVE_HEAVY:
                return POTREBY_HYR_MOTION_ATTACK_HEAVY;
            case POTREBY_MOVE_SPECIAL:
                return POTREBY_HYR_MOTION_ATTACK_SPECIAL;
            default:
                return POTREBY_HYR_MOTION_INVALID;
        }
    }

    if (fighter->is_guarding != 0U) {
        return POTREBY_HYR_MOTION_GUARD;
    }

    if (fighter->is_moving != 0U) {
        return POTREBY_HYR_MOTION_WALK;
    }

    return POTREBY_HYR_MOTION_IDLE;
}

PotrebyHyrStatus potreby_hyr_presentation_init(
    PotrebyHyrPresentationBridge *bridge,
    const PotrebyHyrFighterAssets assets[POTREBY_FIGHTER_COUNT],
    const PotrebyMatchSnapshot *snapshot) {
    PotrebyHyrPresentationBridge next;
    uint8_t index;

    if (bridge == NULL || assets == NULL || !match_snapshot_valid(snapshot)) {
        return POTREBY_HYR_INVALID_ARGUMENT;
    }

    memset(&next, 0, sizeof(next));
    for (index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        PotrebyHyrMotion motion;
        PotrebyHyrStatus asset_status;

        asset_status = validate_assets(&assets[index]);
        if (asset_status != POTREBY_HYR_OK) {
            return asset_status;
        }

        next.assets[index] = assets[index];
        motion = potreby_hyr_presentation_motion_for_fighter(&snapshot->fighters[index]);
        if (motion == POTREBY_HYR_MOTION_INVALID) {
            return POTREBY_HYR_INVALID_ARGUMENT;
        }

        if (hyr_presentation_animation_start(
                &next.assets[index].clips[(uint8_t)motion],
                &next.tracks[index].player) != HYR_PRESENTATION_OK) {
            return POTREBY_HYR_INVALID_ASSET;
        }

        next.tracks[index].motion = (uint8_t)motion;
        next.tracks[index].initialized = 1U;
    }

    next.frame_index = snapshot->frame_index;
    next.magic = POTREBY_HYR_BRIDGE_MAGIC;
    *bridge = next;
    return POTREBY_HYR_OK;
}

PotrebyHyrStatus potreby_hyr_presentation_advance(
    PotrebyHyrPresentationBridge *bridge,
    const PotrebyMatchSnapshot *snapshot) {
    PotrebyHyrTrack next_tracks[POTREBY_FIGHTER_COUNT];
    uint64_t elapsed_ticks;
    uint8_t index;

    if (!bridge_valid(bridge) || !match_snapshot_valid(snapshot)) {
        return POTREBY_HYR_INVALID_ARGUMENT;
    }
    if (snapshot->frame_index < bridge->frame_index) {
        return POTREBY_HYR_STALE_FRAME;
    }

    elapsed_ticks = snapshot->frame_index - bridge->frame_index;
    if (elapsed_ticks > HYR_PRESENTATION_MAX_ADVANCE_TICKS) {
        return POTREBY_HYR_CAPACITY_EXCEEDED;
    }

    memcpy(next_tracks, bridge->tracks, sizeof(next_tracks));
    for (index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        PotrebyHyrMotion motion =
            potreby_hyr_presentation_motion_for_fighter(&snapshot->fighters[index]);
        PotrebyHyrTrack *track = &next_tracks[index];
        const HyrPresentationClip *clip;

        if (motion == POTREBY_HYR_MOTION_INVALID) {
            return POTREBY_HYR_INVALID_ARGUMENT;
        }

        clip = &bridge->assets[index].clips[(uint8_t)motion];
        if ((uint8_t)motion != track->motion) {
            if (hyr_presentation_animation_start(clip, &track->player) != HYR_PRESENTATION_OK) {
                return POTREBY_HYR_INVALID_ASSET;
            }
            track->motion = (uint8_t)motion;
        } else if (elapsed_ticks != 0U) {
            size_t required_events = 0U;
            HyrPresentationResult result = hyr_presentation_animation_advance(
                clip, &track->player, (uint32_t)elapsed_ticks,
                NULL, 0U, &required_events);
            if (result != HYR_PRESENTATION_OK || required_events != 0U) {
                return POTREBY_HYR_INVALID_ASSET;
            }
        }
    }

    memcpy(bridge->tracks, next_tracks, sizeof(next_tracks));
    bridge->frame_index = snapshot->frame_index;
    return POTREBY_HYR_OK;
}

static HyrCombatAction action_for_motion(uint8_t motion) {
    switch ((PotrebyHyrMotion)motion) {
        case POTREBY_HYR_MOTION_ATTACK_LIGHT:
            return HYR_ACTION_LIGHT_ATTACK;
        case POTREBY_HYR_MOTION_ATTACK_HEAVY:
            return HYR_ACTION_HEAVY_ATTACK;
        case POTREBY_HYR_MOTION_ATTACK_SPECIAL:
            return HYR_ACTION_SPECIAL;
        case POTREBY_HYR_MOTION_GUARD:
            return HYR_ACTION_BLOCK;
        default:
            return HYR_ACTION_IDLE;
    }
}

PotrebyHyrStatus potreby_hyr_presentation_render(
    const PotrebyHyrPresentationBridge *bridge,
    const PotrebyMatchSnapshot *snapshot,
    uint32_t interpolation_alpha_q16,
    HyrPresentationSurface target,
    HyrPresentationCamera camera,
    uint32_t clear_argb) {
    HyrPresentationFighter fighters[POTREBY_FIGHTER_COUNT];
    uint8_t index;

    if (!bridge_valid(bridge) || !match_snapshot_valid(snapshot) ||
        interpolation_alpha_q16 > POTREBY_HYR_PRESENTATION_INTERPOLATION_ONE ||
        snapshot->frame_index != bridge->frame_index) {
        return POTREBY_HYR_INVALID_ARGUMENT;
    }

    memset(fighters, 0, sizeof(fighters));
    for (index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighterSnapshot *source = &snapshot->fighters[index];
        const PotrebyHyrFighterAssets *assets = &bridge->assets[index];
        const PotrebyHyrTrack *track = &bridge->tracks[index];
        HyrCombatFighterView *view = &fighters[index].fighter;
        int32_t x_q16 = 0;
        uint32_t health_permille;

        if (potreby_match_interpolated_x_q16(
                snapshot, index, interpolation_alpha_q16, &x_q16) != POTREBY_OK) {
            return POTREBY_HYR_INVALID_ARGUMENT;
        }

        health_permille =
            ((uint32_t)source->health * HYR_COMBAT_HEALTH_MAX) / source->max_health;

        view->handle.slot = index;
        view->handle.reserved = 0U;
        view->handle.generation = 1U;
        view->position.x = x_q16;
        view->position.y = 0;
        view->velocity.x = 0;
        view->velocity.y = 0;
        view->facing = source->facing > 0 ? HYR_FACING_E : HYR_FACING_W;
        view->action = action_for_motion(track->motion);
        view->posture = HYR_POSTURE_STANDING;
        view->health = (uint16_t)health_permille;
        view->stamina = HYR_COMBAT_STAMINA_MAX;
        view->action_elapsed_ticks = source->state_frames;
        view->stun_ticks = 0U;
        if (source->state == POTREBY_STATE_HITSTUN ||
            source->state == POTREBY_STATE_BLOCKSTUN) {
            view->stun_ticks = source->state_frames;
        }
        view->invulnerability_ticks = 0U;
        view->faction = index;
        view->control = HYR_CONTROL_PLAYER;
        view->is_active = 1U;

        fighters[index].atlas = assets->atlas;
        fighters[index].clip = &assets->clips[track->motion];
        fighters[index].player = &track->player;
        fighters[index].scale_x_q16 = assets->scale_x_q16;
        fighters[index].scale_y_q16 = assets->scale_y_q16;
        fighters[index].layer = assets->layer;
        fighters[index].flip_x = 0U;
        fighters[index].flip_y = 0U;
        fighters[index].tint_argb = assets->tint_argb;
    }

    if (hyr_presentation_render(
            fighters, POTREBY_FIGHTER_COUNT, target, camera, clear_argb) != HYR_PRESENTATION_OK) {
        return POTREBY_HYR_RENDER_FAILED;
    }

    return POTREBY_HYR_OK;
}

const char *potreby_hyr_presentation_status_name(PotrebyHyrStatus status) {
    switch (status) {
        case POTREBY_HYR_OK: return "ok";
        case POTREBY_HYR_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_HYR_INVALID_ASSET: return "invalid HopeYouRise asset";
        case POTREBY_HYR_STALE_FRAME: return "stale simulation frame";
        case POTREBY_HYR_CAPACITY_EXCEEDED: return "presentation tick capacity exceeded";
        case POTREBY_HYR_RENDER_FAILED: return "HopeYouRise presentation failed";
        default: return "unknown Potreby/HopeYouRise status";
    }
}
