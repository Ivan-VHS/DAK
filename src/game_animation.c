#include "dak/game/animation.h"

#include <limits.h>
#include <string.h>

#define ANIMATION_Q16_ONE DAK_GAME_ANIMATION_Q16_ONE

static int loop_mode_valid(uint32_t mode) {
    return mode == (uint32_t)DAK_GAME_ANIMATION_ONCE ||
           mode == (uint32_t)DAK_GAME_ANIMATION_LOOP ||
           mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG;
}

static int blend_mode_valid(uint16_t mode) {
    return mode <= (uint16_t)DAK_GAME_ANIMATION_BLEND_SCREEN;
}

static int player_valid(const DakGameAnimationPlayer *player) {
    return player != NULL &&
           player->struct_size == (uint32_t)sizeof(*player) &&
           player->abi_major == DAK_GAME_ANIMATION_ABI_MAJOR &&
           player->abi_minor <= DAK_GAME_ANIMATION_ABI_MINOR &&
           player->initialized == 1U &&
           player->reserved == 0U &&
           player->time_fraction_remainder < (uint32_t)ANIMATION_Q16_ONE &&
           player->completed <= 1U &&
           (player->direction == 1 || player->direction == -1) &&
           (player->clip_id == 0U || loop_mode_valid(player->loop_mode));
}

static uint64_t frame_duration_q16(const DakGameAnimationFrame *frame) {
    return (uint64_t)frame->duration_ticks * ANIMATION_Q16_ONE;
}

static uint64_t cycle_duration_q16(const DakGameAnimationClip *clip, uint32_t mode) {
    uint64_t ticks = clip->total_duration_ticks;
    if (mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG && clip->frame_count > 1U) {
        ticks = (ticks * UINT64_C(2)) -
                (uint64_t)clip->frames[0].duration_ticks -
                (uint64_t)clip->frames[clip->frame_count - 1U].duration_ticks;
    }
    return ticks * ANIMATION_Q16_ONE;
}

static size_t frame_asset_count(const DakGameAnimationFrame *frame) {
    return frame->part_count + (frame->asset_id != 0U ? 1U : 0U);
}

static void pose_fill(const DakGameAnimationPlayer *player,
                      const DakGameAnimationClip *clip,
                      DakGameAnimationPose *pose_out) {
    const DakGameAnimationFrame *frame = &clip->frames[(size_t)player->frame_index];
    memset(pose_out, 0, sizeof(*pose_out));
    pose_out->struct_size = (uint32_t)sizeof(*pose_out);
    pose_out->abi_major = DAK_GAME_ANIMATION_ABI_MAJOR;
    pose_out->abi_minor = DAK_GAME_ANIMATION_ABI_MINOR;
    pose_out->clip_id = clip->clip_id;
    pose_out->asset_id = frame->asset_id;
    pose_out->frame_index = player->frame_index;
    pose_out->parts = frame->parts;
    pose_out->part_count = frame->part_count;
    pose_out->palette_id = frame->palette_id;
    pose_out->support_x_q16 = frame->support_x_q16;
    pose_out->support_y_q16 = frame->support_y_q16;
    pose_out->draw_offset_x_q16 = frame->draw_offset_x_q16;
    pose_out->draw_offset_y_q16 = frame->draw_offset_y_q16;
    pose_out->root_motion_x_q16 = frame->root_motion_x_q16;
    pose_out->root_motion_y_q16 = frame->root_motion_y_q16;
    pose_out->layer = frame->layer;
    pose_out->phase = frame->phase;
    pose_out->flags = frame->flags;
    pose_out->completed = player->completed;
    pose_out->loop_count = player->loop_count;
}

static void player_step_forward(DakGameAnimationPlayer *player,
                                const DakGameAnimationClip *clip) {
    if (player->loop_mode == (uint32_t)DAK_GAME_ANIMATION_LOOP) {
        if (player->frame_index + UINT64_C(1) < (uint64_t)clip->frame_count) {
            ++player->frame_index;
        } else {
            player->frame_index = 0U;
            ++player->loop_count;
        }
        return;
    }

    if (player->loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG) {
        if (clip->frame_count == 1U) {
            ++player->loop_count;
        } else if (player->direction > 0) {
            if (player->frame_index + UINT64_C(1) < (uint64_t)clip->frame_count) {
                ++player->frame_index;
            } else {
                player->direction = -1;
                --player->frame_index;
                if (player->frame_index == 0U) {
                    player->direction = 1;
                    ++player->loop_count;
                }
            }
        } else if (player->frame_index > 1U) {
            --player->frame_index;
        } else {
            player->frame_index = 0U;
            player->direction = 1;
            ++player->loop_count;
        }
        return;
    }

    if (player->frame_index + UINT64_C(1) < (uint64_t)clip->frame_count) {
        ++player->frame_index;
    } else {
        player->completed = 1U;
        player->frame_elapsed_q16 = frame_duration_q16(&clip->frames[(size_t)player->frame_index]);
    }
}

static void prefetch_step(uint64_t *frame_index, int32_t *direction,
                          const DakGameAnimationClip *clip, uint32_t mode) {
    if (mode == (uint32_t)DAK_GAME_ANIMATION_LOOP) {
        *frame_index = (*frame_index + UINT64_C(1) < (uint64_t)clip->frame_count)
            ? *frame_index + UINT64_C(1) : 0U;
    } else if (mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG) {
        if (clip->frame_count == 1U) return;
        if (*direction > 0) {
            if (*frame_index + UINT64_C(1) < (uint64_t)clip->frame_count) {
                ++(*frame_index);
            } else {
                *direction = -1;
                --(*frame_index);
                if (*frame_index == 0U) *direction = 1;
            }
        } else if (*frame_index > 1U) {
            --(*frame_index);
        } else {
            *frame_index = 0U;
            *direction = 1;
        }
    } else if (*frame_index + UINT64_C(1) < (uint64_t)clip->frame_count) {
        ++(*frame_index);
    }
}

DakGameStatus dak_game_animation_clip_validate(const DakGameAnimationClip *clip) {
    uint64_t total = 0U;
    size_t index;
    if (clip == NULL || clip->frames == NULL || clip->frame_count == 0U ||
        clip->clip_id == 0U || !loop_mode_valid(clip->loop_mode) ||
        clip->reserved != 0U) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    if (clip->struct_size != (uint32_t)sizeof(*clip) ||
        clip->abi_major != DAK_GAME_ANIMATION_ABI_MAJOR ||
        clip->abi_minor > DAK_GAME_ANIMATION_ABI_MINOR) {
        return DAK_GAME_ABI_MISMATCH;
    }
    for (index = 0U; index < clip->frame_count; ++index) {
        const DakGameAnimationFrame *frame = &clip->frames[index];
        size_t part_index;
        if ((frame->asset_id == 0U && frame->part_count == 0U) ||
            (frame->part_count != 0U && frame->parts == NULL) ||
            frame->duration_ticks == 0U ||
            frame->phase > (uint16_t)DAK_GAME_ANIMATION_PHASE_SETTLE ||
            (frame->flags & (uint16_t)~(DAK_GAME_ANIMATION_FRAME_KEEP_SILHOUETTE |
                                        DAK_GAME_ANIMATION_FRAME_DISABLE_SECONDARY_VFX)) != 0U) {
            return DAK_GAME_INVALID_ARGUMENT;
        }
        for (part_index = 0U; part_index < frame->part_count; ++part_index) {
            const DakGameAnimationPart *part = &frame->parts[part_index];
            if (part->asset_id == 0U || !blend_mode_valid(part->blend_mode) ||
                part->scale_x_q16 < 0 || part->scale_y_q16 < 0 ||
                (part->flags & (uint16_t)~(DAK_GAME_ANIMATION_FRAME_KEEP_SILHOUETTE |
                                           DAK_GAME_ANIMATION_FRAME_DISABLE_SECONDARY_VFX)) != 0U) {
                return DAK_GAME_INVALID_ARGUMENT;
            }
        }
        if (total > UINT64_MAX - (uint64_t)frame->duration_ticks) {
            return DAK_GAME_NUMERIC_OVERFLOW;
        }
        total += (uint64_t)frame->duration_ticks;
    }
    if (total == 0U || total != clip->total_duration_ticks ||
        total > (UINT64_MAX / ANIMATION_Q16_ONE) / UINT64_C(2)) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    return DAK_GAME_OK;
}

DakGameStatus dak_game_animation_player_init(DakGameAnimationPlayer *player) {
    if (player == NULL) return DAK_GAME_INVALID_ARGUMENT;
    memset(player, 0, sizeof(*player));
    player->struct_size = (uint32_t)sizeof(*player);
    player->abi_major = DAK_GAME_ANIMATION_ABI_MAJOR;
    player->abi_minor = DAK_GAME_ANIMATION_ABI_MINOR;
    player->playback_rate_q16 = ANIMATION_Q16_ONE;
    player->direction = 1;
    player->initialized = 1U;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_animation_play(DakGameAnimationPlayer *player,
                                      const DakGameAnimationClip *clip,
                                      uint64_t playback_rate_q16) {
    DakGameStatus status;
    if (!player_valid(player)) return DAK_GAME_NOT_INITIALIZED;
    status = dak_game_animation_clip_validate(clip);
    if (status != DAK_GAME_OK) return status;
    if (playback_rate_q16 == 0U || playback_rate_q16 > DAK_GAME_ANIMATION_MAX_RATE_Q16) {
        return DAK_GAME_INVALID_ARGUMENT;
    }

    player->clip_id = clip->clip_id;
    player->loop_count = 0U;
    player->frame_elapsed_q16 = 0U;
    player->playback_rate_q16 = playback_rate_q16;
    player->frame_index = 0U;
    player->direction = 1;
    player->loop_mode = clip->loop_mode;
    player->completed = 0U;
    player->time_fraction_remainder = 0U;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_animation_advance(DakGameAnimationPlayer *player,
                                         const DakGameAnimationClip *clip,
                                         uint64_t delta_ticks,
                                         uint64_t world_time_scale_q16,
                                         DakGameAnimationPose *pose_out) {
    DakGameAnimationPlayer working;
    uint64_t scale_product;
    uint64_t numerator;
    uint64_t remaining_q16;
    uint64_t duration_q16;

    if (!player_valid(player)) return DAK_GAME_NOT_INITIALIZED;
    if (pose_out == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (player->clip_id == 0U) return DAK_GAME_NOT_INITIALIZED;
    if (clip == NULL || clip->clip_id != player->clip_id ||
        clip->struct_size != (uint32_t)sizeof(*clip) ||
        clip->abi_major != DAK_GAME_ANIMATION_ABI_MAJOR ||
        clip->abi_minor > DAK_GAME_ANIMATION_ABI_MINOR ||
        clip->frames == NULL || clip->frame_count == 0U ||
        player->frame_index >= (uint64_t)clip->frame_count) {
        return DAK_GAME_STALE_HANDLE;
    }
    if (world_time_scale_q16 > DAK_GAME_ANIMATION_MAX_RATE_Q16 ||
        player->playback_rate_q16 == 0U ||
        player->playback_rate_q16 > DAK_GAME_ANIMATION_MAX_RATE_Q16) {
        return DAK_GAME_INVALID_ARGUMENT;
    }

    working = *player;
    remaining_q16 = 0U;
    if (working.completed == 0U && delta_ticks != 0U && world_time_scale_q16 != 0U) {
        if (working.playback_rate_q16 > UINT64_MAX / world_time_scale_q16) {
            return DAK_GAME_NUMERIC_OVERFLOW;
        }
        scale_product = working.playback_rate_q16 * world_time_scale_q16;
        if (delta_ticks > (UINT64_MAX - (uint64_t)working.time_fraction_remainder) / scale_product) {
            return DAK_GAME_NUMERIC_OVERFLOW;
        }
        numerator = delta_ticks * scale_product + (uint64_t)working.time_fraction_remainder;
        remaining_q16 = numerator / ANIMATION_Q16_ONE;
        working.time_fraction_remainder = (uint32_t)(numerator % ANIMATION_Q16_ONE);
    }

    while (remaining_q16 != 0U && working.completed == 0U) {
        if (working.loop_mode != (uint32_t)DAK_GAME_ANIMATION_ONCE &&
            working.frame_index == 0U && working.direction > 0 &&
            working.frame_elapsed_q16 == 0U) {
            const uint64_t cycle_q16 = cycle_duration_q16(clip, working.loop_mode);
            const uint64_t full_cycles = remaining_q16 / cycle_q16;
            if (full_cycles != 0U) {
                if (working.loop_count > UINT64_MAX - full_cycles) {
                    return DAK_GAME_NUMERIC_OVERFLOW;
                }
                working.loop_count += full_cycles;
                remaining_q16 %= cycle_q16;
                if (remaining_q16 == 0U) break;
            }
        }

        duration_q16 = frame_duration_q16(&clip->frames[(size_t)working.frame_index]);
        if (working.frame_elapsed_q16 >= duration_q16) return DAK_GAME_INVALID_ARGUMENT;
        if (remaining_q16 < duration_q16 - working.frame_elapsed_q16) {
            working.frame_elapsed_q16 += remaining_q16;
            remaining_q16 = 0U;
        } else {
            remaining_q16 -= duration_q16 - working.frame_elapsed_q16;
            working.frame_elapsed_q16 = 0U;
            if (working.loop_mode == (uint32_t)DAK_GAME_ANIMATION_ONCE &&
                working.frame_index + UINT64_C(1) >= (uint64_t)clip->frame_count) {
                working.completed = 1U;
                working.frame_elapsed_q16 = duration_q16;
            } else {
                if (working.loop_mode == (uint32_t)DAK_GAME_ANIMATION_LOOP &&
                    working.frame_index == (uint64_t)(clip->frame_count - 1U) &&
                    working.loop_count == UINT64_MAX) {
                    return DAK_GAME_NUMERIC_OVERFLOW;
                }
                if (working.loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG &&
                    ((working.frame_index <= 1U && working.direction < 0) ||
                     clip->frame_count == 1U) &&
                    working.loop_count == UINT64_MAX) {
                    return DAK_GAME_NUMERIC_OVERFLOW;
                }
                player_step_forward(&working, clip);
            }
        }
    }

    *player = working;
    pose_fill(&working, clip, pose_out);
    return DAK_GAME_OK;
}

DakGameStatus dak_game_animation_collect_prefetch(const DakGameAnimationPlayer *player,
                                                   const DakGameAnimationClip *clip,
                                                   size_t lookahead_frames,
                                                   uint64_t *asset_ids,
                                                   size_t asset_capacity,
                                                   size_t *required_count_out) {
    size_t frame_steps;
    size_t required = 0U;
    size_t step;
    uint64_t frame_index;
    int32_t direction;

    if (!player_valid(player)) return DAK_GAME_NOT_INITIALIZED;
    if (required_count_out == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (player->clip_id == 0U) return DAK_GAME_NOT_INITIALIZED;
    if (clip == NULL || clip->clip_id != player->clip_id ||
        clip->struct_size != (uint32_t)sizeof(*clip) ||
        clip->abi_major != DAK_GAME_ANIMATION_ABI_MAJOR ||
        clip->abi_minor > DAK_GAME_ANIMATION_ABI_MINOR ||
        clip->frames == NULL || clip->frame_count == 0U ||
        player->frame_index >= (uint64_t)clip->frame_count) {
        return DAK_GAME_STALE_HANDLE;
    }
    if (player->completed != 0U || lookahead_frames == 0U || clip->frame_count <= 1U) {
        *required_count_out = 0U;
        return DAK_GAME_OK;
    }

    if (player->loop_mode == (uint32_t)DAK_GAME_ANIMATION_ONCE) {
        frame_steps = clip->frame_count - (size_t)player->frame_index - 1U;
    } else if (player->loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG) {
        frame_steps = clip->frame_count > SIZE_MAX / 2U
            ? SIZE_MAX : (clip->frame_count * 2U) - 2U;
    } else {
        frame_steps = clip->frame_count;
    }
    if (frame_steps > lookahead_frames) frame_steps = lookahead_frames;

    frame_index = player->frame_index;
    direction = player->direction;
    for (step = 0U; step < frame_steps; ++step) {
        size_t frame_assets;
        prefetch_step(&frame_index, &direction, clip, player->loop_mode);
        frame_assets = frame_asset_count(&clip->frames[(size_t)frame_index]);
        if (required > SIZE_MAX - frame_assets) return DAK_GAME_NUMERIC_OVERFLOW;
        required += frame_assets;
    }
    *required_count_out = required;
    if (required == 0U) return DAK_GAME_OK;
    if (asset_ids == NULL || asset_capacity < required) return DAK_GAME_BUFFER_TOO_SMALL;

    frame_index = player->frame_index;
    direction = player->direction;
    required = 0U;
    for (step = 0U; step < frame_steps; ++step) {
        const DakGameAnimationFrame *frame;
        size_t part_index;
        prefetch_step(&frame_index, &direction, clip, player->loop_mode);
        frame = &clip->frames[(size_t)frame_index];
        if (frame->asset_id != 0U) asset_ids[required++] = frame->asset_id;
        for (part_index = 0U; part_index < frame->part_count; ++part_index) {
            asset_ids[required++] = frame->parts[part_index].asset_id;
        }
    }
    return DAK_GAME_OK;
}
