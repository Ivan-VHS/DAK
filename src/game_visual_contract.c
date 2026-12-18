#include "dak/game/visual_contract.h"

#define DAK_GAME_VISUAL_KNOWN_FLAGS \
    (DAK_GAME_VISUAL_NEAREST_NEIGHBOR | DAK_GAME_VISUAL_BILINEAR_FILTER | \
     DAK_GAME_VISUAL_PIXEL_SNAP | DAK_GAME_VISUAL_ROOT_CENTER_PIVOT | \
     DAK_GAME_VISUAL_RIM_LIGHT | DAK_GAME_VISUAL_CONTACT_SHADOW | \
     DAK_GAME_VISUAL_DEBUG_OVERLAY | DAK_GAME_VISUAL_REDUCED_FLASH | \
     DAK_GAME_VISUAL_REDUCED_SHAKE | DAK_GAME_VISUAL_HUD_16_9 | \
     DAK_GAME_VISUAL_HUD_16_10 | DAK_GAME_VISUAL_HUD_21_9 | \
     DAK_GAME_VISUAL_SELECTIVE_OUTLINE | DAK_GAME_VISUAL_CANONICAL_WHITE | \
     DAK_GAME_VISUAL_MINIMAL_HUD | DAK_GAME_VISUAL_HEADLESS | \
     DAK_GAME_VISUAL_FACELESS | DAK_GAME_VISUAL_LIMBLESS | \
     DAK_GAME_VISUAL_NON_BILATERAL | DAK_GAME_VISUAL_NO_SKIN_OR_HAIR | \
     DAK_GAME_VISUAL_NO_PHOTOGRAPHIC_LIKENESS | DAK_GAME_VISUAL_NO_HUMAN_CLOTHING)

#define DAK_GAME_VISUAL_REQUIRED_FLAGS \
    (DAK_GAME_VISUAL_NEAREST_NEIGHBOR | DAK_GAME_VISUAL_PIXEL_SNAP | \
     DAK_GAME_VISUAL_ROOT_CENTER_PIVOT | DAK_GAME_VISUAL_RIM_LIGHT | \
     DAK_GAME_VISUAL_CONTACT_SHADOW | DAK_GAME_VISUAL_DEBUG_OVERLAY | \
     DAK_GAME_VISUAL_REDUCED_FLASH | DAK_GAME_VISUAL_REDUCED_SHAKE | \
     DAK_GAME_VISUAL_HUD_16_9 | DAK_GAME_VISUAL_HUD_16_10 | \
     DAK_GAME_VISUAL_HUD_21_9 | DAK_GAME_VISUAL_SELECTIVE_OUTLINE | \
     DAK_GAME_VISUAL_CANONICAL_WHITE | DAK_GAME_VISUAL_MINIMAL_HUD | \
     DAK_GAME_VISUAL_HEADLESS | DAK_GAME_VISUAL_FACELESS | \
     DAK_GAME_VISUAL_LIMBLESS | DAK_GAME_VISUAL_NON_BILATERAL | \
     DAK_GAME_VISUAL_NO_SKIN_OR_HAIR | DAK_GAME_VISUAL_NO_PHOTOGRAPHIC_LIKENESS | \
     DAK_GAME_VISUAL_NO_HUMAN_CLOTHING)

DakGameVisualStatus dak_game_visual_profile_validate(const DakGameVisualProfile *profile) {
    if (profile == 0) return DAK_GAME_VISUAL_INVALID_ARGUMENT;
    if (profile->struct_size != (uint32_t)sizeof(*profile) ||
        profile->abi_major != DAK_GAME_VISUAL_ABI_MAJOR ||
        profile->abi_minor > DAK_GAME_VISUAL_ABI_MINOR) return DAK_GAME_VISUAL_ABI_MISMATCH;
    if (profile->reserved != 0U) return DAK_GAME_VISUAL_INVALID_ARGUMENT;
    if (profile->logical_width < 320U || profile->logical_width > 1920U ||
        profile->logical_height < 180U || profile->logical_height > 1080U ||
        (profile->logical_width % 2U) != 0U || (profile->logical_height % 2U) != 0U)
        return DAK_GAME_VISUAL_INVALID_CANVAS;
    if (profile->integer_scale < 1U || profile->integer_scale > 8U) return DAK_GAME_VISUAL_INVALID_SCALE;
    if (profile->palette_colors < 16U || profile->palette_colors > 32U) return DAK_GAME_VISUAL_INVALID_PALETTE;
    if (profile->background_saturation_permille < 750U || profile->background_saturation_permille > 850U)
        return DAK_GAME_VISUAL_INVALID_BACKGROUND_SATURATION;
    if (profile->hud_safe_margin_px < 8U || profile->hud_safe_margin_px > 128U)
        return DAK_GAME_VISUAL_INVALID_HUD_MARGIN;
    if (profile->atlas_padding_px < 2U || profile->atlas_padding_px > 4U)
        return DAK_GAME_VISUAL_INVALID_ATLAS_PADDING;
    if (profile->outline_width_px != 1U) return DAK_GAME_VISUAL_INVALID_OUTLINE;
    if (profile->shape_modules < 3U || profile->shape_modules > 8U)
        return DAK_GAME_VISUAL_INVALID_SHAPE_MODULES;
    if (profile->material_ramp_stops < 2U || profile->material_ramp_stops > 4U)
        return DAK_GAME_VISUAL_INVALID_MATERIAL_RAMP;
    if (profile->logic_fps != 60U) return DAK_GAME_VISUAL_INVALID_FRAME_RATE;
    if (profile->main_light_sources != 1U) return DAK_GAME_VISUAL_INVALID_LIGHTING;
    if (profile->vfx_occlusion_frames > 3U) return DAK_GAME_VISUAL_INVALID_VFX_OCCLUSION;
    if (profile->hit_reaction_archetypes < 4U || profile->hit_reaction_archetypes > 6U)
        return DAK_GAME_VISUAL_INVALID_HIT_REACTIONS;
    if ((profile->visual_flags & ~((uint32_t)DAK_GAME_VISUAL_KNOWN_FLAGS)) != 0U)
        return DAK_GAME_VISUAL_UNKNOWN_FLAGS;
    if ((profile->visual_flags & DAK_GAME_VISUAL_BILINEAR_FILTER) != 0U)
        return DAK_GAME_VISUAL_BILINEAR_FOR_PIXEL_ART;
    if ((profile->visual_flags & DAK_GAME_VISUAL_REQUIRED_FLAGS) != DAK_GAME_VISUAL_REQUIRED_FLAGS)
        return DAK_GAME_VISUAL_MISSING_REQUIRED_FLAG;
    return DAK_GAME_VISUAL_OK;
}

const char *dak_game_visual_status_name(DakGameVisualStatus status) {
    switch (status) {
        case DAK_GAME_VISUAL_OK: return "ok";
        case DAK_GAME_VISUAL_INVALID_ARGUMENT: return "invalid argument";
        case DAK_GAME_VISUAL_ABI_MISMATCH: return "ABI mismatch";
        case DAK_GAME_VISUAL_INVALID_CANVAS: return "invalid logical canvas";
        case DAK_GAME_VISUAL_INVALID_SCALE: return "invalid integer scale";
        case DAK_GAME_VISUAL_INVALID_PALETTE: return "palette must contain 16-32 colors";
        case DAK_GAME_VISUAL_INVALID_BACKGROUND_SATURATION: return "background saturation must be 750-850 permille";
        case DAK_GAME_VISUAL_INVALID_HUD_MARGIN: return "invalid HUD safe margin";
        case DAK_GAME_VISUAL_INVALID_ATLAS_PADDING: return "atlas padding must be 2-4 pixels";
        case DAK_GAME_VISUAL_INVALID_OUTLINE: return "outline must be one base pixel";
        case DAK_GAME_VISUAL_INVALID_SHAPE_MODULES: return "nonhuman silhouette must use 3-8 separated shape modules";
        case DAK_GAME_VISUAL_INVALID_MATERIAL_RAMP: return "nonhuman material ramp must use 2-4 stops";
        case DAK_GAME_VISUAL_INVALID_FRAME_RATE: return "logic frame rate must be 60 FPS";
        case DAK_GAME_VISUAL_INVALID_LIGHTING: return "scene must declare one main light source";
        case DAK_GAME_VISUAL_INVALID_VFX_OCCLUSION: return "VFX may occlude the fighter for at most three frames";
        case DAK_GAME_VISUAL_INVALID_HIT_REACTIONS: return "hit reaction archetypes must be 4-6";
        case DAK_GAME_VISUAL_UNKNOWN_FLAGS: return "unknown visual profile flags";
        case DAK_GAME_VISUAL_MISSING_REQUIRED_FLAG: return "required visual profile flag is missing";
        case DAK_GAME_VISUAL_BILINEAR_FOR_PIXEL_ART: return "bilinear filtering is forbidden for pixel atlases";
        default: return "unknown visual contract status";
    }
}
