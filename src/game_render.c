#include "dak/game/render.h"

#include <limits.h>
#include <string.h>

static int render_loop_mode_valid(uint32_t mode) {
    return mode == (uint32_t)DAK_GAME_ANIMATION_ONCE ||
           mode == (uint32_t)DAK_GAME_ANIMATION_LOOP ||
           mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG;
}

#define KNOWN_FRAME_FLAGS (DAK_RENDER_FRAME_PIXEL_ART | DAK_RENDER_FRAME_MIP_SAFE)
#define KNOWN_SPRITE_FLAGS (DAK_RENDER_SPRITE_PIXEL_ART | DAK_RENDER_SPRITE_PIXEL_SNAP | \
                            DAK_RENDER_SPRITE_FLIP_X | DAK_RENDER_SPRITE_FLIP_Y | \
                            DAK_RENDER_SPRITE_HAS_SUPPORT)

static const DakGameRenderPage *find_page(const DakGameRenderCatalog *catalog, uint32_t id) {
    size_t low = 0U, high = catalog->page_count;
    while (low < high) {
        const size_t mid = low + (high - low) / 2U;
        if (catalog->pages[mid].page_id < id) low = mid + 1U;
        else high = mid;
    }
    return low < catalog->page_count && catalog->pages[low].page_id == id
        ? &catalog->pages[low] : NULL;
}

static const DakGameRenderFrame *find_frame(const DakGameRenderCatalog *catalog, uint64_t id) {
    size_t low = 0U, high = catalog->frame_count;
    while (low < high) {
        const size_t mid = low + (high - low) / 2U;
        if (catalog->frames[mid].asset_id < id) low = mid + 1U;
        else high = mid;
    }
    return low < catalog->frame_count && catalog->frames[low].asset_id == id
        ? &catalog->frames[low] : NULL;
}

static int frame_is_valid(const DakGameRenderFrame *f, const DakGameRenderPage *p) {
    if (f->asset_id == 0U || f->page_id == 0U || f->width == 0U || f->height == 0U ||
        f->x > p->width || f->y > p->height ||
        f->width > p->width - f->x || f->height > p->height - f->y ||
        f->width > (uint32_t)(INT32_MAX / INT32_C(65536)) ||
        f->height > (uint32_t)(INT32_MAX / INT32_C(65536)) ||
        (f->flags & ~(uint32_t)KNOWN_FRAME_FLAGS) != 0U) return 0;
    if ((f->flags & DAK_RENDER_FRAME_MIP_SAFE) != 0U && f->extrusion_pixels < 2U) return 0;
    if (f->pivot_x_q16 < 0 || f->pivot_y_q16 < 0 ||
        (uint64_t)f->pivot_x_q16 > (uint64_t)f->width * UINT64_C(65536) ||
        (uint64_t)f->pivot_y_q16 > (uint64_t)f->height * UINT64_C(65536)) return 0;
    return 1;
}

DakGameStatus dak_game_render_catalog_validate(const DakGameRenderCatalog *catalog) {
    size_t i, j;
    const DakGameRenderFrame *fallback;
    const DakGameRenderPage *fallback_page;
    if (catalog == NULL || catalog->frames == NULL || catalog->frame_count == 0U ||
        catalog->pages == NULL || catalog->page_count == 0U || catalog->fallback_asset_id == 0U)
        return DAK_GAME_INVALID_ARGUMENT;

    for (i = 0U; i < catalog->page_count; ++i) {
        const DakGameRenderPage *p = &catalog->pages[i];
        if (p->page_id == 0U || p->texture_set_id == 0U || p->width == 0U || p->height == 0U ||
            p->mip_levels == 0U || p->alpha_mode > (uint16_t)DAK_RENDER_ALPHA_PREMULTIPLIED ||
            p->pixel_format > (uint16_t)DAK_RENDER_PIXEL_INDEX8 || p->resident > 1U || (i != 0U && catalog->pages[i - 1U].page_id >= p->page_id))
            return DAK_GAME_INVALID_ARGUMENT;
        for (j = 0U; j < i; ++j) {
            const DakGameRenderPage *q = &catalog->pages[j];
            if (q->texture_set_id == p->texture_set_id &&
                (q->width != p->width || q->height != p->height ||
                 q->mip_levels != p->mip_levels || q->alpha_mode != p->alpha_mode ||
                 q->pixel_format != p->pixel_format || q->texture_layer == p->texture_layer)) return DAK_GAME_INVALID_ARGUMENT;
        }
    }

    for (i = 0U; i < catalog->frame_count; ++i) {
        const DakGameRenderFrame *f = &catalog->frames[i];
        const DakGameRenderPage *p = find_page(catalog, f->page_id);
        if (p == NULL || !frame_is_valid(f, p) ||
            (i != 0U && catalog->frames[i - 1U].asset_id >= f->asset_id))
            return DAK_GAME_INVALID_ARGUMENT;
    }

    fallback = find_frame(catalog, catalog->fallback_asset_id);
    if (fallback == NULL) return DAK_GAME_NOT_FOUND;
    fallback_page = find_page(catalog, fallback->page_id);
    if (fallback_page == NULL || fallback_page->resident == 0U) return DAK_GAME_NOT_FOUND;
    return DAK_GAME_OK;
}


static int timeline_part_valid(const DakGameAnimationPart *part) {
    return part != NULL && part->asset_id != 0U &&
        part->blend_mode <= (uint16_t)DAK_GAME_ANIMATION_BLEND_SCREEN &&
        part->scale_x_q16 >= 0 && part->scale_y_q16 >= 0 &&
        (part->flags & (uint16_t)~(DAK_GAME_ANIMATION_FRAME_KEEP_SILHOUETTE |
                                  DAK_GAME_ANIMATION_FRAME_DISABLE_SECONDARY_VFX)) == 0U;
}

static size_t timeline_entry_count_for_clip(const DakGameAnimationClip *clip) {
    if (clip->loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG &&
        clip->frame_count > 1U) return (clip->frame_count - 1U) * 2U;
    return clip->frame_count;
}

DakGameStatus dak_game_render_timeline_build(const DakGameAnimationClip *clips,
    size_t clip_count, DakGameRenderTimelineClip *timeline_clips, size_t clip_capacity,
    DakGameRenderTimelineFrame *timeline_frames, size_t frame_capacity,
    DakGameAnimationPart *timeline_parts, size_t part_capacity,
    DakGameRenderTimelineEntry *timeline_entries, size_t entry_capacity,
    DakGameRenderTimelineBuildReport *report) {
    size_t i, required_frames = 0U, required_parts = 0U, required_entries = 0U;
    size_t frame_cursor = 0U, part_cursor = 0U, entry_cursor = 0U;

    if (report == NULL) return DAK_GAME_INVALID_ARGUMENT;
    memset(report, 0, sizeof(*report));
    report->struct_size = (uint32_t)sizeof(*report);
    report->required_clips = clip_count;
    if (clip_count == 0U) return DAK_GAME_OK;
    if (clips == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (clip_count > (size_t)UINT32_MAX) return DAK_GAME_NUMERIC_OVERFLOW;

    for (i = 0U; i < clip_count; ++i) {
        DakGameStatus status = dak_game_animation_clip_validate(&clips[i]);
        size_t j;
        if (status != DAK_GAME_OK) return status;
        if (clips[i].frame_count > (size_t)UINT32_MAX ||
            (clips[i].loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG &&
             clips[i].frame_count > ((size_t)UINT32_MAX / 2U) + 1U))
            return DAK_GAME_NUMERIC_OVERFLOW;
        if (required_frames > (size_t)UINT32_MAX - clips[i].frame_count)
            return DAK_GAME_NUMERIC_OVERFLOW;
        required_frames += clips[i].frame_count;
        if (required_entries > (size_t)UINT32_MAX -
            timeline_entry_count_for_clip(&clips[i])) return DAK_GAME_NUMERIC_OVERFLOW;
        required_entries += timeline_entry_count_for_clip(&clips[i]);
        for (j = 0U; j < clips[i].frame_count; ++j) {
            if (clips[i].frames[j].part_count > (size_t)UINT32_MAX ||
                required_parts > (size_t)UINT32_MAX - clips[i].frames[j].part_count)
                return DAK_GAME_NUMERIC_OVERFLOW;
            required_parts += clips[i].frames[j].part_count;
        }
    }

    report->required_frames = required_frames;
    report->required_parts = required_parts;
    report->required_entries = required_entries;
    if (timeline_clips == NULL || timeline_frames == NULL || timeline_entries == NULL ||
        (required_parts != 0U && timeline_parts == NULL) ||
        clip_capacity < clip_count || frame_capacity < required_frames ||
        part_capacity < required_parts || entry_capacity < required_entries)
        return DAK_GAME_BUFFER_TOO_SMALL;

    for (i = 0U; i < clip_count; ++i) {
        const DakGameAnimationClip *source = &clips[i];
        DakGameRenderTimelineClip *target = &timeline_clips[i];
        size_t local_frame, local_part;
        uint64_t cycle_tick = 0U;

        memset(target, 0, sizeof(*target));
        target->clip_id = source->clip_id;
        target->total_duration_ticks = source->total_duration_ticks;
        target->loop_mode = source->loop_mode;
        target->first_frame = (uint32_t)frame_cursor;
        target->frame_count = (uint32_t)source->frame_count;
        target->first_part = (uint32_t)part_cursor;
        target->first_entry = (uint32_t)entry_cursor;
        target->entry_count = (uint32_t)timeline_entry_count_for_clip(source);

        for (local_frame = 0U; local_frame < source->frame_count; ++local_frame) {
            const DakGameAnimationFrame *in = &source->frames[local_frame];
            DakGameRenderTimelineFrame *out = &timeline_frames[frame_cursor + local_frame];
            out->asset_id = in->asset_id;
            out->first_part = (uint32_t)part_cursor;
            out->part_count = (uint32_t)in->part_count;
            out->duration_ticks = in->duration_ticks;
            out->palette_id = in->palette_id;
            out->support_x_q16 = in->support_x_q16;
            out->support_y_q16 = in->support_y_q16;
            out->draw_offset_x_q16 = in->draw_offset_x_q16;
            out->draw_offset_y_q16 = in->draw_offset_y_q16;
            out->layer = in->layer;
            out->phase = in->phase;
            out->flags = in->flags;
            for (local_part = 0U; local_part < in->part_count; ++local_part) {
                timeline_parts[part_cursor++] = in->parts[local_part];
            }
        }

        for (local_frame = 0U; local_frame < target->entry_count; ++local_frame) {
            size_t frame_local;
            DakGameRenderTimelineEntry *entry = &timeline_entries[entry_cursor + local_frame];
            if (local_frame < source->frame_count) {
                frame_local = local_frame;
            } else {
                frame_local = (source->frame_count - 2U) -
                    (local_frame - source->frame_count);
            }
            entry->start_tick = cycle_tick;
            entry->frame_index = target->first_frame + (uint32_t)frame_local;
            entry->reserved = 0U;
            cycle_tick += (uint64_t)source->frames[frame_local].duration_ticks;
        }
        target->cycle_duration_ticks = cycle_tick;
        frame_cursor += source->frame_count;
        entry_cursor += target->entry_count;
        target->part_count = (uint32_t)(part_cursor - target->first_part);
    }

    {
        const DakGameRenderTimelineCatalog catalog = {
            timeline_clips, clip_count, timeline_frames, required_frames,
            timeline_parts, required_parts, timeline_entries, required_entries
        };
        const DakGameStatus status = dak_game_render_timeline_catalog_validate(&catalog);
        if (status != DAK_GAME_OK) return status;
    }
    return DAK_GAME_OK;
}

DakGameStatus dak_game_render_timeline_catalog_validate(
    const DakGameRenderTimelineCatalog *catalog) {
    size_t clip_index, frame_cursor = 0U, part_cursor = 0U, entry_cursor = 0U;
    if (catalog == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (catalog->clip_count == 0U) {
        return catalog->frame_count == 0U && catalog->part_count == 0U &&
               catalog->entry_count == 0U ? DAK_GAME_OK : DAK_GAME_INVALID_ARGUMENT;
    }
    if (catalog->clip_count > (size_t)UINT32_MAX ||
        catalog->frame_count > (size_t)UINT32_MAX ||
        catalog->part_count > (size_t)UINT32_MAX ||
        catalog->entry_count > (size_t)UINT32_MAX)
        return DAK_GAME_NUMERIC_OVERFLOW;
    if (catalog->clips == NULL || catalog->frames == NULL || catalog->entries == NULL ||
        (catalog->part_count != 0U && catalog->parts == NULL))
        return DAK_GAME_INVALID_ARGUMENT;

    for (clip_index = 0U; clip_index < catalog->clip_count; ++clip_index) {
        const DakGameRenderTimelineClip *clip = &catalog->clips[clip_index];
        uint64_t frame_ticks = 0U, cycle_ticks = 0U;
        size_t local_frame, local_entry, expected_entries;
        if (clip->clip_id == 0U || clip->total_duration_ticks == 0U ||
            clip->total_duration_ticks > UINT64_MAX / UINT64_C(65536) ||
            clip->cycle_duration_ticks == 0U ||
            clip->cycle_duration_ticks > UINT64_MAX / UINT64_C(65536) ||
            clip->frame_count == 0U || clip->first_frame != (uint32_t)frame_cursor ||
            clip->first_part != (uint32_t)part_cursor ||
            clip->first_entry != (uint32_t)entry_cursor ||
            clip->frame_count > catalog->frame_count - frame_cursor ||
            clip->entry_count > catalog->entry_count - entry_cursor ||
            !render_loop_mode_valid(clip->loop_mode))
            return DAK_GAME_INVALID_ARGUMENT;
        if (clip->loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG &&
            clip->frame_count > (SIZE_MAX / 2U) + 1U) return DAK_GAME_NUMERIC_OVERFLOW;
        expected_entries = clip->loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG &&
            clip->frame_count > 1U ? (clip->frame_count - 1U) * 2U : clip->frame_count;
        if (clip->entry_count != expected_entries) return DAK_GAME_INVALID_ARGUMENT;

        for (local_frame = 0U; local_frame < clip->frame_count; ++local_frame) {
            const DakGameRenderTimelineFrame *frame =
                &catalog->frames[frame_cursor + local_frame];
            size_t p;
            if ((frame->asset_id == 0U && frame->part_count == 0U) ||
                frame->duration_ticks == 0U ||
                frame->phase > (uint16_t)DAK_GAME_ANIMATION_PHASE_SETTLE ||
                (frame->flags & (uint16_t)~(DAK_GAME_ANIMATION_FRAME_KEEP_SILHOUETTE |
                                            DAK_GAME_ANIMATION_FRAME_DISABLE_SECONDARY_VFX)) != 0U ||
                frame->first_part != (uint32_t)part_cursor ||
                frame->part_count > catalog->part_count - part_cursor)
                return DAK_GAME_INVALID_ARGUMENT;
            for (p = 0U; p < frame->part_count; ++p) {
                if (!timeline_part_valid(&catalog->parts[part_cursor + p]))
                    return DAK_GAME_INVALID_ARGUMENT;
            }
            part_cursor += frame->part_count;
            if (frame_ticks > UINT64_MAX - (uint64_t)frame->duration_ticks)
                return DAK_GAME_NUMERIC_OVERFLOW;
            frame_ticks += (uint64_t)frame->duration_ticks;
        }
        if (frame_ticks != clip->total_duration_ticks ||
            part_cursor - (size_t)clip->first_part != (size_t)clip->part_count)
            return DAK_GAME_INVALID_ARGUMENT;

        for (local_entry = 0U; local_entry < clip->entry_count; ++local_entry) {
            size_t expected_local_frame;
            const DakGameRenderTimelineEntry *entry =
                &catalog->entries[entry_cursor + local_entry];
            const DakGameRenderTimelineFrame *frame;
            if (local_entry < clip->frame_count) {
                expected_local_frame = local_entry;
            } else {
                expected_local_frame = (clip->frame_count - 2U) -
                    (local_entry - clip->frame_count);
            }
            if (entry->reserved != 0U ||
                entry->frame_index != clip->first_frame + (uint32_t)expected_local_frame ||
                entry->start_tick != cycle_ticks)
                return DAK_GAME_INVALID_ARGUMENT;
            frame = &catalog->frames[entry->frame_index];
            if (cycle_ticks > UINT64_MAX - (uint64_t)frame->duration_ticks)
                return DAK_GAME_NUMERIC_OVERFLOW;
            cycle_ticks += (uint64_t)frame->duration_ticks;
        }
        if (clip->loop_mode == (uint32_t)DAK_GAME_ANIMATION_PING_PONG &&
            clip->frame_count > 1U) {
            const uint64_t endpoints = (uint64_t)
                catalog->frames[frame_cursor].duration_ticks +
                (uint64_t)catalog->frames[frame_cursor + clip->frame_count - 1U].duration_ticks;
            if (clip->total_duration_ticks > UINT64_MAX / UINT64_C(2) ||
                cycle_ticks != (clip->total_duration_ticks * UINT64_C(2)) - endpoints)
                return DAK_GAME_INVALID_ARGUMENT;
        } else if (cycle_ticks != clip->total_duration_ticks) {
            return DAK_GAME_INVALID_ARGUMENT;
        }

        frame_cursor += clip->frame_count;
        entry_cursor += clip->entry_count;
    }

    if (frame_cursor != catalog->frame_count || part_cursor != catalog->part_count ||
        entry_cursor != catalog->entry_count)
        return DAK_GAME_INVALID_ARGUMENT;
    return DAK_GAME_OK;
}

static DakGameStatus multiply_q16_u64(uint64_t value, uint64_t scale_q16,
                                      uint64_t *result_out) {
    if (result_out == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (scale_q16 != 0U && value > UINT64_MAX / scale_q16)
        return DAK_GAME_NUMERIC_OVERFLOW;
    *result_out = (value * scale_q16) / UINT64_C(65536);
    return DAK_GAME_OK;
}

DakGameStatus dak_game_render_timeline_resolve(
    const DakGameRenderTimelineCatalog *catalog,
    const DakGameRenderTimelineTrack *track,
    uint64_t current_time_q16,
    DakGameRenderTimelineResolved *resolved_out) {
    const DakGameRenderTimelineClip *clip;
    uint64_t combined_rate_q16, elapsed_q16, position_q16, period_q16;
    uint64_t position_tick;
    size_t low, high, local_entry;
    DakGameStatus status;

    if (catalog == NULL || track == NULL || resolved_out == NULL ||
        catalog->clips == NULL || catalog->clip_count == 0U ||
        catalog->frames == NULL || catalog->frame_count == 0U ||
        catalog->entries == NULL || track->clip_index >= catalog->clip_count ||
        (track->direction != 1 && track->direction != -1) ||
        track->playback_rate_q16 == 0U ||
        track->playback_rate_q16 > DAK_GAME_RENDER_MAX_RATE_Q16 ||
        track->world_time_scale_q16 > DAK_GAME_RENDER_MAX_RATE_Q16 ||
        track->start_time_q16 > current_time_q16)
        return DAK_GAME_INVALID_ARGUMENT;

    clip = &catalog->clips[track->clip_index];
    if (clip->entry_count == 0U || clip->cycle_duration_ticks == 0U ||
        !render_loop_mode_valid(clip->loop_mode) ||
        clip->first_entry > catalog->entry_count ||
        clip->entry_count > catalog->entry_count - clip->first_entry ||
        clip->first_frame > catalog->frame_count ||
        clip->frame_count > catalog->frame_count - clip->first_frame ||
        clip->total_duration_ticks > UINT64_MAX / UINT64_C(65536) ||
        clip->cycle_duration_ticks > UINT64_MAX / UINT64_C(65536))
        return DAK_GAME_INVALID_ARGUMENT;

    combined_rate_q16 =
        ((uint64_t)track->playback_rate_q16 * (uint64_t)track->world_time_scale_q16) /
        UINT64_C(65536);
    status = multiply_q16_u64(current_time_q16 - track->start_time_q16,
                              combined_rate_q16, &elapsed_q16);
    if (status != DAK_GAME_OK) return status;
    resolved_out->completed = 0U;
    if (clip->loop_mode == (uint32_t)DAK_GAME_ANIMATION_ONCE) {
        const uint64_t total_q16 = clip->total_duration_ticks * UINT64_C(65536);
        if (track->direction > 0) {
            if (elapsed_q16 > UINT64_MAX - track->local_time_offset_q16)
                return DAK_GAME_NUMERIC_OVERFLOW;
            elapsed_q16 += track->local_time_offset_q16;
            if (elapsed_q16 >= total_q16) {
                position_q16 = total_q16 - UINT64_C(1);
                resolved_out->completed = 1U;
            } else {
                position_q16 = elapsed_q16;
            }
        } else {
            const uint64_t start_position = track->local_time_offset_q16 >= total_q16
                ? total_q16 - UINT64_C(1) : track->local_time_offset_q16;
            if (elapsed_q16 >= start_position) {
                position_q16 = 0U;
                resolved_out->completed = 1U;
            } else {
                position_q16 = start_position - elapsed_q16;
            }
        }
    } else {
        period_q16 = clip->cycle_duration_ticks * UINT64_C(65536);
        {
            const uint64_t base = track->local_time_offset_q16 % period_q16;
            const uint64_t delta = elapsed_q16 % period_q16;
            if (track->direction > 0) {
                position_q16 = base >= period_q16 - delta
                    ? base - (period_q16 - delta) : base + delta;
            } else {
                position_q16 = base >= delta ? base - delta : period_q16 - (delta - base);
            }
        }
    }

    position_tick = position_q16 >> 16;
    low = 0U;
    high = clip->entry_count;
    while (low < high) {
        const size_t mid = low + (high - low) / 2U;
        const DakGameRenderTimelineEntry *entry =
            &catalog->entries[(size_t)clip->first_entry + mid];
        if (entry->start_tick <= position_tick) low = mid + 1U;
        else high = mid;
    }
    local_entry = low == 0U ? 0U : low - 1U;
    resolved_out->frame_index =
        catalog->entries[(size_t)clip->first_entry + local_entry].frame_index;
    if (resolved_out->frame_index >= catalog->frame_count ||
        resolved_out->frame_index < clip->first_frame ||
        resolved_out->frame_index >= clip->first_frame + clip->frame_count)
        return DAK_GAME_INVALID_ARGUMENT;
    resolved_out->local_time_q16 = position_q16;
    return DAK_GAME_OK;
}

static int32_t add_checked(int32_t a, int32_t b, int *valid) {
    const int64_t sum = (int64_t)a + (int64_t)b;
    if (sum > INT32_MAX || sum < INT32_MIN) {
        *valid = 0;
        return 0;
    }
    return (int32_t)sum;
}

static int32_t mul_q16_checked(int32_t a, int32_t b, int *valid) {
    const int64_t value = ((int64_t)a * (int64_t)b) / INT64_C(65536);
    if (value > INT32_MAX || value < INT32_MIN) {
        *valid = 0;
        return 0;
    }
    return (int32_t)value;
}

DakGameStatus dak_game_render_expand_pose(const DakGameRenderSprite *actor,
    const DakGameAnimationPose *pose, DakGameRenderSprite *output,
    size_t output_capacity, size_t *required_count_out) {
    size_t i, required = 0U, out = 0U;
    int valid = 1;
    if (actor == NULL || pose == NULL || required_count_out == NULL ||
        pose->struct_size != (uint32_t)sizeof(*pose) ||
        pose->abi_major != DAK_GAME_ANIMATION_ABI_MAJOR ||
        pose->abi_minor > DAK_GAME_ANIMATION_ABI_MINOR ||
        (pose->part_count != 0U && pose->parts == NULL) ||
        (pose->asset_id == 0U && pose->part_count == 0U) ||
        actor->scale_x_q16 <= 0 || actor->scale_y_q16 <= 0 ||
        actor->local_scale_x_q16 <= 0 || actor->local_scale_y_q16 <= 0)
        return DAK_GAME_INVALID_ARGUMENT;

    if (pose->asset_id != 0U) {
        ++required;
        (void)add_checked(actor->layer, pose->layer, &valid);
    }
    for (i = 0U; i < pose->part_count; ++i) {
        const DakGameAnimationPart *p = &pose->parts[i];
        if (p->scale_x_q16 < 0 || p->scale_y_q16 < 0 ||
            p->blend_mode > (uint16_t)DAK_GAME_ANIMATION_BLEND_SCREEN ||
            (p->asset_id == 0U && p->scale_x_q16 != 0 && p->scale_y_q16 != 0))
            return DAK_GAME_INVALID_ARGUMENT;
        if (p->scale_x_q16 != 0 && p->scale_y_q16 != 0) {
            ++required;
            (void)add_checked(actor->offset_x_q16, p->offset_x_q16, &valid);
            (void)add_checked(actor->offset_y_q16, p->offset_y_q16, &valid);
            (void)mul_q16_checked(actor->local_scale_x_q16, p->scale_x_q16, &valid);
            (void)mul_q16_checked(actor->local_scale_y_q16, p->scale_y_q16, &valid);
            (void)add_checked(actor->local_rotation_turns_q16, p->rotation_turns_q16, &valid);
            (void)add_checked(actor->layer, pose->layer, &valid);
            (void)add_checked(add_checked(actor->layer, pose->layer, &valid), p->layer, &valid);
        }
    }
    if (!valid) return DAK_GAME_NUMERIC_OVERFLOW;
    *required_count_out = required;
    if (required == 0U) return DAK_GAME_OK;
    if (output == NULL || output_capacity < required) return DAK_GAME_BUFFER_TOO_SMALL;

    if (pose->asset_id != 0U) {
        DakGameRenderSprite *s = &output[out++];
        *s = *actor;
        s->asset_id = pose->asset_id;
        s->layer = add_checked(actor->layer, pose->layer, &valid);
        s->support_x_q16 = pose->support_x_q16;
        s->support_y_q16 = pose->support_y_q16;
        s->draw_offset_x_q16 = pose->draw_offset_x_q16;
        s->draw_offset_y_q16 = pose->draw_offset_y_q16;
        s->flags |= DAK_RENDER_SPRITE_HAS_SUPPORT;
        if (pose->palette_id != 0U) s->palette_id = pose->palette_id;
    }
    for (i = 0U; i < pose->part_count; ++i) {
        const DakGameAnimationPart *p = &pose->parts[i];
        DakGameRenderSprite *s;
        if (p->scale_x_q16 == 0 || p->scale_y_q16 == 0) continue;
        s = &output[out++];
        *s = *actor;
        s->asset_id = p->asset_id;
        s->offset_x_q16 = add_checked(actor->offset_x_q16, p->offset_x_q16, &valid);
        s->offset_y_q16 = add_checked(actor->offset_y_q16, p->offset_y_q16, &valid);
        s->local_scale_x_q16 = mul_q16_checked(actor->local_scale_x_q16, p->scale_x_q16, &valid);
        s->local_scale_y_q16 = mul_q16_checked(actor->local_scale_y_q16, p->scale_y_q16, &valid);
        s->local_rotation_turns_q16 = add_checked(actor->local_rotation_turns_q16,
                                                    p->rotation_turns_q16, &valid);
        s->layer = add_checked(add_checked(actor->layer, pose->layer, &valid), p->layer, &valid);
        s->support_x_q16 = 0;
        s->support_y_q16 = 0;
        /* Frame-level visual offset applies to every component of the pose. */
        s->draw_offset_x_q16 = pose->draw_offset_x_q16;
        s->draw_offset_y_q16 = pose->draw_offset_y_q16;
        s->flags &= ~(uint32_t)DAK_RENDER_SPRITE_HAS_SUPPORT;
        s->blend_mode = (uint16_t)(p->blend_mode + 1U);
        if (p->palette_id != 0U) s->palette_id = p->palette_id;
        else if (pose->palette_id != 0U) s->palette_id = pose->palette_id;
    }
    return valid ? DAK_GAME_OK : DAK_GAME_NUMERIC_OVERFLOW;
}


DakGameStatus dak_game_render_expand_timeline_frame(
    const DakGameRenderTimelineCatalog *catalog, uint32_t frame_index,
    const DakGameRenderSprite *actor, DakGameRenderSprite *output,
    size_t output_capacity, size_t *required_count_out) {
    const DakGameRenderTimelineFrame *frame;
    DakGameAnimationPose pose;
    if (catalog == NULL || catalog->frames == NULL ||
        frame_index >= catalog->frame_count || required_count_out == NULL)
        return DAK_GAME_INVALID_ARGUMENT;
    frame = &catalog->frames[frame_index];
    if (frame->part_count > 0U &&
        (catalog->parts == NULL || frame->first_part > catalog->part_count ||
         frame->part_count > catalog->part_count - frame->first_part))
        return DAK_GAME_INVALID_ARGUMENT;
    memset(&pose, 0, sizeof(pose));
    pose.struct_size = (uint32_t)sizeof(pose);
    pose.abi_major = DAK_GAME_ANIMATION_ABI_MAJOR;
    pose.abi_minor = DAK_GAME_ANIMATION_ABI_MINOR;
    pose.frame_index = frame_index;
    pose.asset_id = frame->asset_id;
    pose.parts = frame->part_count == 0U ? NULL : &catalog->parts[frame->first_part];
    pose.part_count = frame->part_count;
    pose.palette_id = frame->palette_id;
    pose.support_x_q16 = frame->support_x_q16;
    pose.support_y_q16 = frame->support_y_q16;
    pose.draw_offset_x_q16 = frame->draw_offset_x_q16;
    pose.draw_offset_y_q16 = frame->draw_offset_y_q16;
    pose.layer = frame->layer;
    pose.phase = frame->phase;
    pose.flags = frame->flags;
    return dak_game_render_expand_pose(actor, &pose, output, output_capacity,
                                       required_count_out);
}

static DakGameStatus resolve_sprite(const DakGameRenderCatalog *catalog,
    const DakGameRenderConfig *config, const DakGameRenderSprite *sprite,
    const DakGameRenderFrame **frame_out, const DakGameRenderPage **page_out,
    uint16_t *sampler_out, uint32_t *placeholder_out) {
    const DakGameRenderFrame *f;
    const DakGameRenderPage *p;
    uint16_t sampler = sprite->sampler;
    uint32_t placeholder = 0U;
    if (sprite->asset_id == 0U || sprite->scale_x_q16 <= 0 || sprite->scale_y_q16 <= 0 ||
        sprite->local_scale_x_q16 <= 0 || sprite->local_scale_y_q16 <= 0 ||
        (sprite->flags & ~(uint32_t)KNOWN_SPRITE_FLAGS) != 0U ||
        sprite->blend_mode > (uint16_t)DAK_RENDER_SCREEN || sampler > (uint16_t)DAK_RENDER_LINEAR_MIPMAP)
        return DAK_GAME_INVALID_ARGUMENT;

    f = find_frame(catalog, sprite->asset_id);
    if (f == NULL) {
        if (config->allow_unknown_placeholder == 0U) return DAK_GAME_NOT_FOUND;
        f = find_frame(catalog, catalog->fallback_asset_id);
        placeholder = 1U;
    }
    if (f == NULL) return DAK_GAME_NOT_FOUND;
    p = find_page(catalog, f->page_id);
    if (p == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (p->resident == 0U) {
        f = find_frame(catalog, catalog->fallback_asset_id);
        if (f == NULL) return DAK_GAME_NOT_FOUND;
        p = find_page(catalog, f->page_id);
        if (p == NULL || p->resident == 0U) return DAK_GAME_NOT_FOUND;
        placeholder = 1U;
    }

    if ((sprite->flags & DAK_RENDER_SPRITE_PIXEL_ART) != 0U ||
        (f->flags & DAK_RENDER_FRAME_PIXEL_ART) != 0U ||
        p->pixel_format == (uint16_t)DAK_RENDER_PIXEL_INDEX8)
        sampler = (uint16_t)DAK_RENDER_NEAREST;
    if (sampler == (uint16_t)DAK_RENDER_LINEAR_MIPMAP &&
        (p->mip_levels <= 1U || (f->flags & DAK_RENDER_FRAME_MIP_SAFE) == 0U))
        return DAK_GAME_INVALID_ARGUMENT;
    if (sprite->blend_mode == (uint16_t)DAK_RENDER_OPAQUE) {
        if (p->alpha_mode != (uint16_t)DAK_RENDER_ALPHA_OPAQUE) return DAK_GAME_INVALID_ARGUMENT;
    } else if (p->alpha_mode != (uint16_t)DAK_RENDER_ALPHA_PREMULTIPLIED) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    *frame_out = f;
    *page_out = p;
    *sampler_out = sampler;
    *placeholder_out = placeholder;
    return DAK_GAME_OK;
}

static uint16_t pass_for(uint16_t blend) {
    if (blend == (uint16_t)DAK_RENDER_OPAQUE) return 0U;
    if (blend == (uint16_t)DAK_RENDER_ADDITIVE) return 2U;
    return 1U;
}

static int key_before(const DakGameRenderSortKey *a, const DakGameRenderSortKey *b) {
    /* Authored layers are the strongest composition boundary across all passes. */
    if (a->layer != b->layer) return a->layer < b->layer;
    if (a->pass != b->pass) return a->pass < b->pass;

    if (a->pass == 1U) {
        /*
         * Premultiplied transparency is order-dependent. Sort far-to-near,
         * then preserve stable authored order for equal depth. Never move a
         * transparent sprite across another one merely to reduce texture binds.
         */
        if (a->depth_q16 != b->depth_q16)
            return a->depth_q16 > b->depth_q16;
        if (a->stable_order != b->stable_order)
            return a->stable_order < b->stable_order;
        return a->source_index < b->source_index;
    }

    /* Opaque and additive passes may optimize texture state after layer order. */
    if (a->texture_set_id != b->texture_set_id)
        return a->texture_set_id < b->texture_set_id;
    if (a->blend_mode != b->blend_mode) return a->blend_mode < b->blend_mode;
    if (a->sampler != b->sampler) return a->sampler < b->sampler;
    if (a->stable_order != b->stable_order) return a->stable_order < b->stable_order;
    return a->source_index < b->source_index;
}

static void stable_sort(DakGameRenderSortKey *keys, DakGameRenderSortKey *scratch, size_t count) {
    size_t width;
    for (width = 1U; width < count;) {
        size_t start = 0U;
        while (start < count) {
            const size_t mid = width < count - start ? start + width : count;
            const size_t end = width < count - mid ? mid + width : count;
            size_t a = start, b = mid, out = start;
            while (a < mid && b < end)
                scratch[out++] = key_before(&keys[b], &keys[a]) ? keys[b++] : keys[a++];
            while (a < mid) scratch[out++] = keys[a++];
            while (b < end) scratch[out++] = keys[b++];
            start = end;
        }
        memcpy(keys, scratch, count * sizeof(*keys));
        if (width > count / 2U) break;
        width *= 2U;
    }
}

static int32_t snap_q16(int32_t v) {
    const int64_t n = v;
    const int64_t rounded = n >= 0
        ? ((n + INT64_C(32768)) / INT64_C(65536)) * INT64_C(65536)
        : -(((-n + INT64_C(32768)) / INT64_C(65536)) * INT64_C(65536));
    if (rounded > INT32_MAX) return INT32_MAX;
    if (rounded < INT32_MIN) return INT32_MIN;
    return (int32_t)rounded;
}

static int32_t uv_edge(uint32_t n, uint32_t d) {
    return (int32_t)(((uint64_t)n * UINT64_C(65536)) / (uint64_t)d);
}

static int32_t uv_center(uint64_t twice_n, uint32_t d) {
    return (int32_t)((twice_n * UINT64_C(65536)) / ((uint64_t)d * UINT64_C(2)));
}

static DakGameStatus fill_instance(const DakGameRenderSprite *s,
    const DakGameRenderFrame *f, const DakGameRenderPage *p, uint16_t sampler,
    uint32_t placeholder, DakGameSpriteInstance *out) {
    int32_t u0, v0, u1, v1;
    if (sampler == (uint16_t)DAK_RENDER_NEAREST || sampler == (uint16_t)DAK_RENDER_LINEAR_MIPMAP) {
        u0 = uv_edge(f->x, p->width);
        v0 = uv_edge(f->y, p->height);
        u1 = uv_edge(f->x + f->width, p->width);
        v1 = uv_edge(f->y + f->height, p->height);
    } else {
        u0 = uv_center((uint64_t)f->x * 2U + 1U, p->width);
        v0 = uv_center((uint64_t)f->y * 2U + 1U, p->height);
        u1 = uv_center((uint64_t)(f->x + f->width) * 2U - 1U, p->width);
        v1 = uv_center((uint64_t)(f->y + f->height) * 2U - 1U, p->height);
    }
    if ((s->flags & DAK_RENDER_SPRITE_FLIP_X) != 0U) { const int32_t t = u0; u0 = u1; u1 = t; }
    if ((s->flags & DAK_RENDER_SPRITE_FLIP_Y) != 0U) { const int32_t t = v0; v0 = v1; v1 = t; }
    memset(out, 0, sizeof(*out));
    out->asset_id = s->asset_id;
    out->resolved_asset_id = f->asset_id;
    out->texture_set_id = p->texture_set_id;
    out->texture_layer = p->texture_layer;
    out->u0_q16 = u0; out->v0_q16 = v0; out->u1_q16 = u1; out->v1_q16 = v1;
    out->width_q16 = (int32_t)((uint64_t)f->width * UINT64_C(65536));
    out->height_q16 = (int32_t)((uint64_t)f->height * UINT64_C(65536));
    out->world_x_q16 = s->world_x_q16;
    out->world_y_q16 = s->world_y_q16;
    if ((s->flags & DAK_RENDER_SPRITE_PIXEL_SNAP) != 0U) {
        out->world_x_q16 = snap_q16(out->world_x_q16);
        out->world_y_q16 = snap_q16(out->world_y_q16);
    }
    out->scale_x_q16 = s->scale_x_q16; out->scale_y_q16 = s->scale_y_q16;
    out->rotation_turns_q16 = s->rotation_turns_q16;
    out->offset_x_q16 = s->offset_x_q16; out->offset_y_q16 = s->offset_y_q16;
    out->local_scale_x_q16 = s->local_scale_x_q16; out->local_scale_y_q16 = s->local_scale_y_q16;
    out->local_rotation_turns_q16 = s->local_rotation_turns_q16;
    out->pivot_x_q16 = f->pivot_x_q16; out->pivot_y_q16 = f->pivot_y_q16;
    out->support_x_q16 = (s->flags & DAK_RENDER_SPRITE_HAS_SUPPORT) != 0U ? s->support_x_q16 : f->pivot_x_q16;
    out->support_y_q16 = (s->flags & DAK_RENDER_SPRITE_HAS_SUPPORT) != 0U ? s->support_y_q16 : f->pivot_y_q16;
    out->draw_offset_x_q16 = s->draw_offset_x_q16; out->draw_offset_y_q16 = s->draw_offset_y_q16;
    out->depth_q16 = s->depth_q16; out->layer = s->layer;
    out->tint_argb = s->tint_argb; out->palette_id = s->palette_id != 0U ? s->palette_id : f->palette_id;
    out->blend_mode = s->blend_mode; out->sampler = sampler;
    if (placeholder != 0U) out->flags |= DAK_RENDER_INSTANCE_PLACEHOLDER;
    if ((s->flags & DAK_RENDER_SPRITE_PIXEL_SNAP) != 0U)
        out->flags |= DAK_RENDER_INSTANCE_PIXEL_SNAP;
    if ((s->flags & DAK_RENDER_SPRITE_FLIP_X) != 0U)
        out->flags |= DAK_RENDER_INSTANCE_FLIP_X;
    if ((s->flags & DAK_RENDER_SPRITE_FLIP_Y) != 0U)
        out->flags |= DAK_RENDER_INSTANCE_FLIP_Y;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_render_build_frame(const DakGameRenderCatalog *catalog,
    const DakGameRenderConfig *config, const DakGameRenderSprite *sprites, size_t count,
    DakGameRenderSortKey *keys, size_t key_capacity, DakGameRenderSortKey *scratch,
    size_t scratch_capacity, DakGameSpriteInstance *instances, size_t instance_capacity,
    DakGameRenderBatch *batches, size_t batch_capacity, DakGameRenderReport *report) {
    size_t i, batch_count = 0U, placeholders = 0U, opaque = 0U, translucent = 0U;
    DakGameStatus status;

    if (report == NULL) return DAK_GAME_INVALID_ARGUMENT;
    memset(report, 0, sizeof(*report));
    report->struct_size = (uint32_t)sizeof(*report);
    report->required_instances = count;
    report->required_sort_keys = count;
    report->required_batches = count;

    if (config == NULL || config->struct_size != (uint32_t)sizeof(*config) ||
        config->abi_major != DAK_GAME_RENDER_ABI_MAJOR ||
        config->abi_minor > DAK_GAME_RENDER_ABI_MINOR || config->reserved != 0U ||
        config->allow_unknown_placeholder > 1U || (count != 0U && sprites == NULL))
        return DAK_GAME_INVALID_ARGUMENT;

    /*
     * Full catalog validation is intentionally a load/refresh operation.
     * This frame loop only checks the stable table envelope; sorting the
     * catalog (including its pages) here would make rendering depend on the
     * total number of off-screen assets.
     */
    if (catalog == NULL || catalog->frames == NULL || catalog->frame_count == 0U ||
        catalog->pages == NULL || catalog->page_count == 0U ||
        catalog->fallback_asset_id == 0U)
        return DAK_GAME_INVALID_ARGUMENT;
    if (count == 0U) return DAK_GAME_OK;
    if (keys == NULL || scratch == NULL ||
        key_capacity < count || scratch_capacity < count)
        return DAK_GAME_BUFFER_TOO_SMALL;

    /* Resolve each asset once; sorted records carry the resolved catalog indices. */
    for (i = 0U; i < count; ++i) {
        const DakGameRenderFrame *f;
        const DakGameRenderPage *p;
        uint16_t sampler;
        uint32_t placeholder;

        status = resolve_sprite(catalog, config, &sprites[i], &f, &p, &sampler, &placeholder);
        if (status != DAK_GAME_OK) return status;

        keys[i].source_index = i;
        keys[i].resolved_frame_index = (size_t)(f - catalog->frames);
        keys[i].resolved_page_index = (size_t)(p - catalog->pages);
        keys[i].placeholder = placeholder;
        keys[i].texture_set_id = p->texture_set_id;
        keys[i].blend_mode = sprites[i].blend_mode;
        keys[i].sampler = sampler;
        keys[i].pass = pass_for(sprites[i].blend_mode);
        keys[i].reserved = 0U;
        keys[i].layer = sprites[i].layer;
        keys[i].depth_q16 = sprites[i].depth_q16;
        keys[i].stable_order = sprites[i].stable_order != 0U
            ? sprites[i].stable_order : (uint64_t)i + 1U;

        if (sprites[i].blend_mode == (uint16_t)DAK_RENDER_OPAQUE) ++opaque;
        else ++translucent;
        if (placeholder != 0U) ++placeholders;
    }

    stable_sort(keys, scratch, count);

    /* Report exact batch capacity rather than forcing one batch slot per sprite. */
    for (i = 0U; i < count; ++i) {
        if (i == 0U ||
            keys[i - 1U].texture_set_id != keys[i].texture_set_id ||
            keys[i - 1U].blend_mode != keys[i].blend_mode ||
            keys[i - 1U].sampler != keys[i].sampler ||
            keys[i - 1U].pass != keys[i].pass)
            ++batch_count;
    }
    report->required_batches = batch_count;
    report->placeholder_count = placeholders;
    report->opaque_count = opaque;
    report->translucent_count = translucent;
    if (instances == NULL || batches == NULL ||
        instance_capacity < count || batch_capacity < batch_count)
        return DAK_GAME_BUFFER_TOO_SMALL;

    batch_count = 0U;
    for (i = 0U; i < count; ++i) {
        const DakGameRenderSortKey *k = &keys[i];
        const DakGameRenderFrame *f = &catalog->frames[k->resolved_frame_index];
        const DakGameRenderPage *p = &catalog->pages[k->resolved_page_index];
        const DakGameRenderSprite *sprite = &sprites[k->source_index];

        status = fill_instance(sprite, f, p, k->sampler, k->placeholder, &instances[i]);
        if (status != DAK_GAME_OK) return status;

        if (batch_count == 0U ||
            batches[batch_count - 1U].texture_set_id != k->texture_set_id ||
            batches[batch_count - 1U].blend_mode != k->blend_mode ||
            batches[batch_count - 1U].sampler != k->sampler ||
            batches[batch_count - 1U].pass != k->pass) {
            DakGameRenderBatch *batch = &batches[batch_count++];
            batch->first_instance = i;
            batch->instance_count = 1U;
            batch->texture_set_id = k->texture_set_id;
            batch->blend_mode = k->blend_mode;
            batch->sampler = k->sampler;
            batch->pass = k->pass;
            batch->reserved = 0U;
        } else {
            ++batches[batch_count - 1U].instance_count;
        }
    }

    report->instance_count = count;
    report->batch_count = batch_count;
    return DAK_GAME_OK;
}
