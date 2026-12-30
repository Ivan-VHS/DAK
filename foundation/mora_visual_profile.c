#include "mora_visual_profile.h"

#define PROFILE_BASE_FIELDS(theme_mode) \
    .abi_version = DAK_MORA_VISUAL_PROFILE_ABI, \
    .struct_size = (uint32_t)sizeof(DakMoraVisualProfile), \
    .profile_id = DAK_MORA_VISUAL_PROFILE_ID_2027, \
    .mode = (uint32_t)(theme_mode), \
    .spacing_px = {4U, 8U, 12U, 16U, 20U, 28U, 36U}, \
    .minimum_target_px = 44U, \
    .top_bar_height_px = 58U, \
    .dock_height_px = 66U, \
    .sidebar_width_px = 260U, \
    .widget_rail_width_px = 316U, \
    .panel_radius_px = 18U, \
    .window_radius_px = 22U, \
    .control_radius_px = 12U, \
    .motion_fast_ms = 120U, \
    .motion_standard_ms = 170U, \
    .motion_spatial_ms = 240U, \
    .reduced_motion_ms = 0U, \
    .max_elevation_levels = 3U, \
    .glass_layers = 1U, \
    .top_highlight_percent = 14U, \
    .shadow_opacity_percent = 20U

static const DakMoraVisualProfile mora_dark = {
    PROFILE_BASE_FIELDS(DAK_MORA_THEME_MODE_DARK),
    .canvas = UINT32_C(0x090A0D),
    .page = UINT32_C(0x111317),
    .surface = UINT32_C(0x191C21),
    .elevated = UINT32_C(0x242830),
    .raised = UINT32_C(0x303640),
    .text = UINT32_C(0xF6F2E8),
    .secondary = UINT32_C(0xD4D0C5),
    .muted = UINT32_C(0xAAA79F),
    .border = UINT32_C(0x4A4D52),
    .accent = UINT32_C(0xE3B72F),
    .on_accent = UINT32_C(0x090A0D),
    .accent_strong = UINT32_C(0xFFE36C),
    .accent_hover = UINT32_C(0xF1C94C),
    .selection = UINT32_C(0x3B382C),
    .focus = UINT32_C(0xFFFFFF),
    .success = UINT32_C(0x8CC9A6),
    .warning = UINT32_C(0xE4B36B),
    .danger = UINT32_C(0xD27A72),
    .info = UINT32_C(0x8FB3CF)
};

static const DakMoraVisualProfile mora_light = {
    PROFILE_BASE_FIELDS(DAK_MORA_THEME_MODE_LIGHT),
    .canvas = UINT32_C(0xE8E6DF),
    .page = UINT32_C(0xF6F4EE),
    .surface = UINT32_C(0xFFFFFF),
    .elevated = UINT32_C(0xF1EFE8),
    .raised = UINT32_C(0xE7E4DB),
    .text = UINT32_C(0x171815),
    .secondary = UINT32_C(0x4D4E49),
    .muted = UINT32_C(0x6E706B),
    .border = UINT32_C(0xCBC9C1),
    .accent = UINT32_C(0xB78B13),
    .on_accent = UINT32_C(0x171815),
    .accent_strong = UINT32_C(0xDDB72A),
    .accent_hover = UINT32_C(0x9A7410),
    .selection = UINT32_C(0xFFF4BF),
    .focus = UINT32_C(0x161711),
    .success = UINT32_C(0x376247),
    .warning = UINT32_C(0x805500),
    .danger = UINT32_C(0x803F49),
    .info = UINT32_C(0x355E70)
};

const DakMoraVisualProfile *dak_mora_visual_profile_2027_dark(void)
{
    return &mora_dark;
}

const DakMoraVisualProfile *dak_mora_visual_profile_2027_light(void)
{
    return &mora_light;
}

const DakMoraVisualProfile *dak_mora_visual_profile_default(void)
{
    return dak_mora_visual_profile_2027_dark();
}

static int color_is_valid(uint32_t color)
{
    return (color & UINT32_C(0xFF000000)) == 0U;
}

static int profile_colors_are_valid(const DakMoraVisualProfile *profile)
{
    return color_is_valid(profile->canvas)
        && color_is_valid(profile->page)
        && color_is_valid(profile->surface)
        && color_is_valid(profile->elevated)
        && color_is_valid(profile->raised)
        && color_is_valid(profile->text)
        && color_is_valid(profile->secondary)
        && color_is_valid(profile->muted)
        && color_is_valid(profile->border)
        && color_is_valid(profile->accent)
        && color_is_valid(profile->on_accent)
        && color_is_valid(profile->accent_strong)
        && color_is_valid(profile->accent_hover)
        && color_is_valid(profile->selection)
        && color_is_valid(profile->focus)
        && color_is_valid(profile->success)
        && color_is_valid(profile->warning)
        && color_is_valid(profile->danger)
        && color_is_valid(profile->info);
}

uint32_t dak_mora_visual_profile_validate(const DakMoraVisualProfile *profile)
{
    uint32_t issues = 0U;
    uint32_t index;

    if (profile == NULL) return UINT32_C(1);
    if (profile->abi_version != DAK_MORA_VISUAL_PROFILE_ABI
        || profile->struct_size != (uint32_t)sizeof(DakMoraVisualProfile)
        || profile->profile_id != DAK_MORA_VISUAL_PROFILE_ID_2027
        || (profile->mode != (uint32_t)DAK_MORA_THEME_MODE_DARK
            && profile->mode != (uint32_t)DAK_MORA_THEME_MODE_LIGHT)) {
        issues |= UINT32_C(1) << 1;
    }
    if (!profile_colors_are_valid(profile)) issues |= UINT32_C(1) << 2;

    if (profile->minimum_target_px < 44U || profile->minimum_target_px > 128U
        || profile->top_bar_height_px < 32U || profile->top_bar_height_px > 128U
        || profile->dock_height_px < 40U || profile->dock_height_px > 128U
        || profile->sidebar_width_px < 180U || profile->sidebar_width_px > 400U
        || profile->widget_rail_width_px < 180U || profile->widget_rail_width_px > 440U
        || profile->panel_radius_px < 4U || profile->panel_radius_px > 48U
        || profile->window_radius_px < 4U || profile->window_radius_px > 48U
        || profile->control_radius_px < 4U || profile->control_radius_px > 32U) {
        issues |= UINT32_C(1) << 3;
    }

    for (index = 0U; index < DAK_MORA_VISUAL_PROFILE_SPACING_COUNT; ++index) {
        if (profile->spacing_px[index] < 2U || profile->spacing_px[index] > 64U
            || (index > 0U && profile->spacing_px[index] <= profile->spacing_px[index - 1U])) {
            issues |= UINT32_C(1) << 4;
            break;
        }
    }

    if (profile->motion_fast_ms > 500U || profile->motion_standard_ms > 500U
        || profile->motion_spatial_ms > 500U || profile->reduced_motion_ms > 100U
        || profile->reduced_motion_ms > profile->motion_fast_ms
        || profile->max_elevation_levels == 0U || profile->max_elevation_levels > 3U
        || profile->glass_layers > 1U || profile->top_highlight_percent > 30U
        || profile->shadow_opacity_percent > 40U) {
        issues |= UINT32_C(1) << 5;
    }

    if (profile->success == profile->warning || profile->success == profile->danger
        || profile->success == profile->info || profile->warning == profile->danger
        || profile->warning == profile->info || profile->danger == profile->info
        || profile->accent == profile->success || profile->accent == profile->warning
        || profile->accent == profile->danger || profile->accent == profile->info
        || profile->on_accent == profile->accent) {
        issues |= UINT32_C(1) << 6;
    }

    return issues;
}

static uint32_t blend_channel(uint32_t from, uint32_t to, uint8_t weight)
{
    const uint32_t inverse = UINT32_C(100) - (uint32_t)weight;
    return (((from * inverse) + (to * (uint32_t)weight) + UINT32_C(50))
            / UINT32_C(100));
}

uint32_t dak_mora_visual_blend(uint32_t from, uint32_t to, uint8_t weight_percent)
{
    uint32_t red;
    uint32_t green;
    uint32_t blue;

    if (weight_percent > 100U || !color_is_valid(from) || !color_is_valid(to)) return 0U;

    red = blend_channel((from >> 16U) & UINT32_C(0xFF),
                        (to >> 16U) & UINT32_C(0xFF), weight_percent);
    green = blend_channel((from >> 8U) & UINT32_C(0xFF),
                          (to >> 8U) & UINT32_C(0xFF), weight_percent);
    blue = blend_channel(from & UINT32_C(0xFF),
                         to & UINT32_C(0xFF), weight_percent);

    return (red << 16U) | (green << 8U) | blue;
}
