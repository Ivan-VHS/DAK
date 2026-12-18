#ifndef DAK_GAME_VISUAL_CONTRACT_H
#define DAK_GAME_VISUAL_CONTRACT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_VISUAL_ABI_MAJOR 1U
#define DAK_GAME_VISUAL_ABI_MINOR 0U

typedef enum DakGameVisualFlag {
    DAK_GAME_VISUAL_NEAREST_NEIGHBOR = UINT32_C(1) << 0,
    DAK_GAME_VISUAL_BILINEAR_FILTER = UINT32_C(1) << 1,
    DAK_GAME_VISUAL_PIXEL_SNAP = UINT32_C(1) << 2,
    DAK_GAME_VISUAL_FLOOR_CENTER_PIVOT = UINT32_C(1) << 3,
    DAK_GAME_VISUAL_RIM_LIGHT = UINT32_C(1) << 4,
    DAK_GAME_VISUAL_CONTACT_SHADOW = UINT32_C(1) << 5,
    DAK_GAME_VISUAL_DEBUG_OVERLAY = UINT32_C(1) << 6,
    DAK_GAME_VISUAL_REDUCED_FLASH = UINT32_C(1) << 7,
    DAK_GAME_VISUAL_REDUCED_SHAKE = UINT32_C(1) << 8,
    DAK_GAME_VISUAL_HUD_16_9 = UINT32_C(1) << 9,
    DAK_GAME_VISUAL_HUD_16_10 = UINT32_C(1) << 10,
    DAK_GAME_VISUAL_HUD_21_9 = UINT32_C(1) << 11,
    DAK_GAME_VISUAL_SELECTIVE_OUTLINE = UINT32_C(1) << 12,
    DAK_GAME_VISUAL_CANONICAL_WHITE = UINT32_C(1) << 13,
    DAK_GAME_VISUAL_MINIMAL_HUD = UINT32_C(1) << 14,
    DAK_GAME_VISUAL_HEADLESS = UINT32_C(1) << 15,
    DAK_GAME_VISUAL_FACELESS = UINT32_C(1) << 16,
    DAK_GAME_VISUAL_LIMBLESS = UINT32_C(1) << 17,
    DAK_GAME_VISUAL_NON_BILATERAL = UINT32_C(1) << 18,
    DAK_GAME_VISUAL_NO_SKIN_OR_HAIR = UINT32_C(1) << 19,
    DAK_GAME_VISUAL_NO_PHOTOGRAPHIC_LIKENESS = UINT32_C(1) << 20,
    DAK_GAME_VISUAL_NO_HUMAN_CLOTHING = UINT32_C(1) << 21
} DakGameVisualFlag;

typedef enum DakGameVisualStatus {
    DAK_GAME_VISUAL_OK = 0,
    DAK_GAME_VISUAL_INVALID_ARGUMENT,
    DAK_GAME_VISUAL_ABI_MISMATCH,
    DAK_GAME_VISUAL_INVALID_CANVAS,
    DAK_GAME_VISUAL_INVALID_SCALE,
    DAK_GAME_VISUAL_INVALID_PALETTE,
    DAK_GAME_VISUAL_INVALID_BACKGROUND_SATURATION,
    DAK_GAME_VISUAL_INVALID_HUD_MARGIN,
    DAK_GAME_VISUAL_INVALID_ATLAS_PADDING,
    DAK_GAME_VISUAL_INVALID_OUTLINE,
    DAK_GAME_VISUAL_INVALID_SHAPE_MODULES,
    DAK_GAME_VISUAL_INVALID_MATERIAL_RAMP,
    DAK_GAME_VISUAL_INVALID_FRAME_RATE,
    DAK_GAME_VISUAL_INVALID_LIGHTING,
    DAK_GAME_VISUAL_INVALID_VFX_OCCLUSION,
    DAK_GAME_VISUAL_INVALID_HIT_REACTIONS,
    DAK_GAME_VISUAL_UNKNOWN_FLAGS,
    DAK_GAME_VISUAL_MISSING_REQUIRED_FLAG,
    DAK_GAME_VISUAL_BILINEAR_FOR_PIXEL_ART
} DakGameVisualStatus;

typedef struct DakGameVisualProfile {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t logical_width;
    uint32_t logical_height;
    uint16_t integer_scale;
    uint16_t palette_colors;
    uint16_t background_saturation_permille;
    uint16_t hud_safe_margin_px;
    uint32_t visual_flags;
    uint8_t atlas_padding_px;
    uint8_t outline_width_px;
    uint8_t shape_modules;
    uint8_t material_ramp_stops;
    uint8_t logic_fps;
    uint8_t main_light_sources;
    uint8_t vfx_occlusion_frames;
    uint8_t hit_reaction_archetypes;
    uint32_t reserved;
} DakGameVisualProfile;

/* Validates visual metadata only; it does not load, alter or render art assets. */
DakGameVisualStatus dak_game_visual_profile_validate(
    const DakGameVisualProfile *profile
);
const char *dak_game_visual_status_name(DakGameVisualStatus status);

#ifdef __cplusplus
}
#endif
#endif
