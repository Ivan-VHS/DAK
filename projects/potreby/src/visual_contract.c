#include "potreby/visual_contract.h"

#include <string.h>

static const PotrebyVisualProfile default_profile = {
    320U, 180U, 960U, 540U, 60U, 16U, 800U,
    16U, 32U, 24U, 2U, 4U, 3U,
    POTREBY_VISUAL_REQUIRED_NONHUMAN_GUARDS,
    POTREBY_VISUAL_REQUIRED_FLAGS,
    UINT32_C(0xFFF4F6F9),
    3U, 1U, 5U, 5U, 4U, 1U, 3U,
    POTREBY_VISUAL_REQUIRED_ASPECT_MASK,
    POTREBY_VISUAL_REQUIRED_DEBUG_MASK,
    POTREBY_VISUAL_PIVOT_FEET_CENTER,
    POTREBY_VISUAL_SAMPLER_NEAREST
};

static int add_fits(uint32_t origin, uint32_t extent, uint32_t padding, uint32_t limit) {
    return origin <= limit && extent <= limit - origin &&
        padding <= limit - origin - extent;
}

static int fixed_string_valid(const char *value, size_t capacity) {
    return value != NULL && capacity > 1U &&
        memchr(value, '\0', capacity) != NULL && value[0] != '\0';
}

PotrebyVisualStatus potreby_visual_profile_default(PotrebyVisualProfile *profile_out) {
    if (profile_out == NULL) return POTREBY_VISUAL_INVALID_ARGUMENT;
    *profile_out = default_profile;
    return POTREBY_VISUAL_OK;
}

PotrebyVisualStatus potreby_visual_profile_validate(const PotrebyVisualProfile *profile) {
    uint32_t scaled_width;
    uint32_t scaled_height;
    if (profile == NULL) return POTREBY_VISUAL_INVALID_ARGUMENT;
    scaled_width = (uint32_t)profile->logical_width * profile->integer_scale;
    scaled_height = (uint32_t)profile->logical_height * profile->integer_scale;
    if (profile->logical_width != 320U || profile->logical_height != 180U ||
        profile->integer_scale != 3U || scaled_width != profile->output_width ||
        scaled_height != profile->output_height ||
        profile->output_width != 960U || profile->output_height != 540U ||
        profile->logic_rate_hz != 60U ||
        profile->palette_colors_min != 16U || profile->palette_colors_max != 32U ||
        profile->palette_colors_default < profile->palette_colors_min ||
        profile->palette_colors_default > profile->palette_colors_max ||
        profile->atlas_padding_min_px < 2U || profile->atlas_padding_max_px > 4U ||
        profile->atlas_padding_min_px > profile->atlas_padding_default_px ||
        profile->atlas_padding_default_px > profile->atlas_padding_max_px ||
        profile->outline_width_px != 1U ||
        profile->hit_reaction_archetypes < 4U || profile->hit_reaction_archetypes > 6U ||
        profile->shape_modules < 3U || profile->shape_modules > 8U ||
        profile->material_ramp_stops < 2U || profile->material_ramp_stops > 4U ||
        profile->background_saturation_permille < 750U ||
        profile->background_saturation_permille > 850U ||
        profile->main_light_sources != 1U ||
        profile->max_fighter_occlusion_frames > 3U ||
        profile->hud_safe_margin_px < 8U || profile->hud_safe_margin_px > 128U ||
        profile->aspect_ratio_mask != POTREBY_VISUAL_REQUIRED_ASPECT_MASK ||
        profile->debug_overlay_mask != POTREBY_VISUAL_REQUIRED_DEBUG_MASK ||
        profile->nonhuman_guard_mask != POTREBY_VISUAL_REQUIRED_NONHUMAN_GUARDS ||
        profile->profile_flags != POTREBY_VISUAL_REQUIRED_FLAGS ||
        profile->canonical_white_argb != UINT32_C(0xFFF4F6F9) ||
        profile->pivot != POTREBY_VISUAL_PIVOT_FEET_CENTER ||
        profile->sampler != POTREBY_VISUAL_SAMPLER_NEAREST) {
        return POTREBY_VISUAL_INVALID_PROFILE;
    }
    return POTREBY_VISUAL_OK;
}

uint32_t potreby_visual_standard_rule_count(void) {
    return POTREBY_VISUAL_STANDARD_RULE_COUNT;
}

PotrebyVisualStatus potreby_visual_atlas_validate(
    const PotrebyVisualAtlasPage *pages,
    size_t page_count,
    const PotrebyVisualSpriteFrame *frames,
    size_t frame_count,
    uint8_t palette_count
) {
    size_t index;
    const PotrebyVisualAtlasPage *first;
    if (pages == NULL || frames == NULL || page_count == 0U || frame_count == 0U ||
        page_count > POTREBY_VISUAL_MAX_ATLAS_PAGES ||
        palette_count < 16U || palette_count > 32U) {
        return POTREBY_VISUAL_INVALID_ARGUMENT;
    }
    first = &pages[0];
    if (first->width == 0U || first->height == 0U ||
        first->texture_set_id == 0U || first->mip_levels == 0U ||
        first->mip_levels > POTREBY_VISUAL_MAX_MIP_LEVELS ||
        (first->pixel_format != POTREBY_VISUAL_PIXEL_RGBA8 &&
         first->pixel_format != POTREBY_VISUAL_PIXEL_INDEX8) ||
        (first->alpha_mode != POTREBY_VISUAL_ALPHA_OPAQUE &&
         first->alpha_mode != POTREBY_VISUAL_ALPHA_STRAIGHT &&
         first->alpha_mode != POTREBY_VISUAL_ALPHA_PREMULTIPLIED)) {
        return POTREBY_VISUAL_INVALID_ATLAS;
    }
    for (index = 0U; index < page_count; ++index) {
        const PotrebyVisualAtlasPage *page = &pages[index];
        if (page->width != first->width || page->height != first->height ||
            page->texture_set_id != first->texture_set_id ||
            page->mip_levels != first->mip_levels ||
            page->pixel_format != first->pixel_format ||
            page->alpha_mode != first->alpha_mode) {
            return POTREBY_VISUAL_INVALID_ATLAS;
        }
        if (page->pixel_format == POTREBY_VISUAL_PIXEL_INDEX8 &&
            page->alpha_mode != POTREBY_VISUAL_ALPHA_PREMULTIPLIED) {
            return POTREBY_VISUAL_INVALID_ATLAS;
        }
    }
    for (index = 0U; index < frame_count; ++index) {
        const PotrebyVisualSpriteFrame *frame = &frames[index];
        const PotrebyVisualAtlasPage *page;
        if (frame->page_index >= page_count || frame->width == 0U ||
            frame->height == 0U || frame->padding_px < 2U ||
            frame->padding_px > 4U ||
            frame->sampler != POTREBY_VISUAL_SAMPLER_NEAREST ||
            frame->pivot_x > frame->width || frame->pivot_y > frame->height) {
            return POTREBY_VISUAL_INVALID_FRAME;
        }
        page = &pages[frame->page_index];
        if (!add_fits(frame->x, frame->width, frame->padding_px, page->width) ||
            !add_fits(frame->y, frame->height, frame->padding_px, page->height)) {
            return POTREBY_VISUAL_INVALID_FRAME;
        }
        if (page->pixel_format == POTREBY_VISUAL_PIXEL_INDEX8) {
            if (frame->palette_index >= palette_count) return POTREBY_VISUAL_INVALID_FRAME;
        } else if (frame->palette_index != 0U) {
            return POTREBY_VISUAL_INVALID_FRAME;
        }
        if (page->mip_levels > 1U &&
            (frame->mip_safe != 1U ||
             frame->edge_extruded_mip_levels < page->mip_levels)) {
            return POTREBY_VISUAL_INVALID_FRAME;
        }
    }
    return POTREBY_VISUAL_OK;
}

PotrebyVisualStatus potreby_visual_animation_validate(
    const PotrebyVisualAnimationContract *animation
) {
    uint32_t visual_frames;
    if (animation == NULL) return POTREBY_VISUAL_INVALID_ARGUMENT;
    visual_frames = (uint32_t)animation->visual_startup_frames +
        animation->visual_active_frames + animation->visual_recovery_frames;
    if (animation->frame_count == 0U || animation->logic_rate_hz != 60U ||
        animation->visual_startup_frames == 0U ||
        animation->visual_active_frames == 0U ||
        animation->visual_recovery_frames == 0U ||
        visual_frames > animation->frame_count ||
        animation->combat_startup_ticks == 0U ||
        animation->combat_active_ticks == 0U ||
        animation->combat_recovery_ticks == 0U ||
        animation->clip_startup_ticks != animation->combat_startup_ticks ||
        animation->clip_active_ticks != animation->combat_active_ticks ||
        animation->clip_recovery_ticks != animation->combat_recovery_ticks ||
        animation->has_anticipation != 1U ||
        animation->has_active_contact_event != 1U ||
        animation->has_follow_through != 1U ||
        animation->mirror_policy > POTREBY_VISUAL_MIRROR_AUTHORED_BOTH_DIRECTIONS) {
        return POTREBY_VISUAL_INVALID_ANIMATION;
    }
    return POTREBY_VISUAL_OK;
}

PotrebyVisualStatus potreby_visual_vfx_validate(const PotrebyVisualVfxContract *vfx) {
    if (vfx == NULL) return POTREBY_VISUAL_INVALID_ARGUMENT;
    if (vfx->fighter_occlusion_frames > 3U ||
        vfx->flash_alpha_permille > 1000U ||
        vfx->screen_shake_amplitude_px > 16U ||
        vfx->screen_shake_duration_frames > 30U ||
        vfx->reduced_flash_supported != 1U ||
        vfx->reduced_shake_supported != 1U ||
        vfx->isolated_super_layer != 1U ||
        vfx->text_bloom_enabled != 0U) {
        return POTREBY_VISUAL_INVALID_VFX;
    }
    return POTREBY_VISUAL_OK;
}

PotrebyVisualStatus potreby_visual_exception_validate(
    const PotrebyVisualException *exception_record
) {
    if (exception_record == NULL) return POTREBY_VISUAL_INVALID_ARGUMENT;
    if (exception_record->rule_id == 0U ||
        exception_record->rule_id > POTREBY_VISUAL_STANDARD_RULE_COUNT ||
        exception_record->expires_at_unix == 0U ||
        exception_record->approved != 1U ||
        !fixed_string_valid(exception_record->owner, sizeof(exception_record->owner)) ||
        !fixed_string_valid(exception_record->approver, sizeof(exception_record->approver)) ||
        !fixed_string_valid(exception_record->justification, sizeof(exception_record->justification)) ||
        !fixed_string_valid(exception_record->evidence_ref, sizeof(exception_record->evidence_ref))) {
        return POTREBY_VISUAL_INVALID_EXCEPTION;
    }
    return POTREBY_VISUAL_OK;
}

const char *potreby_visual_status_name(PotrebyVisualStatus status) {
    switch (status) {
        case POTREBY_VISUAL_OK: return "ok";
        case POTREBY_VISUAL_INVALID_ARGUMENT: return "invalid-argument";
        case POTREBY_VISUAL_INVALID_PROFILE: return "invalid-profile";
        case POTREBY_VISUAL_INVALID_ATLAS: return "invalid-atlas";
        case POTREBY_VISUAL_INVALID_FRAME: return "invalid-frame";
        case POTREBY_VISUAL_INVALID_ANIMATION: return "invalid-animation";
        case POTREBY_VISUAL_INVALID_VFX: return "invalid-vfx";
        case POTREBY_VISUAL_INVALID_EXCEPTION: return "invalid-exception";
        default: return "unknown";
    }
}
