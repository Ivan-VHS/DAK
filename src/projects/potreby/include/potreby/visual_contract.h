#ifndef POTREBY_VISUAL_CONTRACT_H
#define POTREBY_VISUAL_CONTRACT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_VISUAL_CONTRACT_ABI 1U
#define POTREBY_VISUAL_STANDARD_VERSION 2U
#define POTREBY_VISUAL_STANDARD_RULE_COUNT 100U
#define POTREBY_VISUAL_MAX_ATLAS_PAGES 64U
#define POTREBY_VISUAL_MAX_MIP_LEVELS 16U
#define POTREBY_VISUAL_REQUIRED_FLAGS UINT16_C(0x07FF)
#define POTREBY_VISUAL_REQUIRED_NONHUMAN_GUARDS UINT16_C(0x07FF)
#define POTREBY_VISUAL_REQUIRED_ASPECT_MASK UINT8_C(0x07)
#define POTREBY_VISUAL_REQUIRED_DEBUG_MASK UINT8_C(0x1F)

typedef enum PotrebyVisualStatus {
    POTREBY_VISUAL_OK = 0,
    POTREBY_VISUAL_INVALID_ARGUMENT,
    POTREBY_VISUAL_INVALID_PROFILE,
    POTREBY_VISUAL_INVALID_ATLAS,
    POTREBY_VISUAL_INVALID_FRAME,
    POTREBY_VISUAL_INVALID_ANIMATION,
    POTREBY_VISUAL_INVALID_VFX,
    POTREBY_VISUAL_INVALID_EXCEPTION
} PotrebyVisualStatus;

typedef enum PotrebyVisualPivot {
    POTREBY_VISUAL_PIVOT_FEET_CENTER = 1
} PotrebyVisualPivot;

typedef enum PotrebyVisualSampler {
    POTREBY_VISUAL_SAMPLER_NEAREST = 1,
    POTREBY_VISUAL_SAMPLER_LINEAR = 2
} PotrebyVisualSampler;

typedef enum PotrebyVisualPixelFormat {
    POTREBY_VISUAL_PIXEL_RGBA8 = 1,
    POTREBY_VISUAL_PIXEL_INDEX8 = 2
} PotrebyVisualPixelFormat;

typedef enum PotrebyVisualAlphaMode {
    POTREBY_VISUAL_ALPHA_OPAQUE = 1,
    POTREBY_VISUAL_ALPHA_STRAIGHT = 2,
    POTREBY_VISUAL_ALPHA_PREMULTIPLIED = 3
} PotrebyVisualAlphaMode;

typedef enum PotrebyVisualMirrorPolicy {
    POTREBY_VISUAL_MIRROR_NEVER = 0,
    POTREBY_VISUAL_MIRROR_SYMMETRIC_ONLY = 1,
    POTREBY_VISUAL_MIRROR_AUTHORED_BOTH_DIRECTIONS = 2
} PotrebyVisualMirrorPolicy;

typedef enum PotrebyVisualProfileFlag {
    POTREBY_VISUAL_FLAG_PIXEL_SNAP = UINT16_C(1) << 0,
    POTREBY_VISUAL_FLAG_SELECTIVE_OUTLINE = UINT16_C(1) << 1,
    POTREBY_VISUAL_FLAG_HIT_BLOCK_DISTINCT = UINT16_C(1) << 2,
    POTREBY_VISUAL_FLAG_ANTICIPATION = UINT16_C(1) << 3,
    POTREBY_VISUAL_FLAG_FOLLOW_THROUGH = UINT16_C(1) << 4,
    POTREBY_VISUAL_FLAG_MIRROR_POLICY = UINT16_C(1) << 5,
    POTREBY_VISUAL_FLAG_REDUCED_FLASH = UINT16_C(1) << 6,
    POTREBY_VISUAL_FLAG_REDUCED_SHAKE = UINT16_C(1) << 7,
    POTREBY_VISUAL_FLAG_GOLDEN_FRAMES = UINT16_C(1) << 8,
    POTREBY_VISUAL_FLAG_VISUAL_DIFF = UINT16_C(1) << 9,
    POTREBY_VISUAL_FLAG_EXCEPTION_REGISTER = UINT16_C(1) << 10
} PotrebyVisualProfileFlag;

typedef struct PotrebyVisualProfile {
    uint16_t logical_width;
    uint16_t logical_height;
    uint16_t output_width;
    uint16_t output_height;
    uint16_t logic_rate_hz;
    uint16_t hud_safe_margin_px;
    uint16_t background_saturation_permille;
    uint16_t palette_colors_min;
    uint16_t palette_colors_max;
    uint16_t palette_colors_default;
    uint16_t atlas_padding_min_px;
    uint16_t atlas_padding_max_px;
    uint16_t atlas_padding_default_px;
    uint16_t nonhuman_guard_mask;
    uint16_t profile_flags;
    uint32_t canonical_white_argb;
    uint8_t integer_scale;
    uint8_t outline_width_px;
    uint8_t hit_reaction_archetypes;
    uint8_t shape_modules;
    uint8_t material_ramp_stops;
    uint8_t main_light_sources;
    uint8_t max_fighter_occlusion_frames;
    uint8_t aspect_ratio_mask;
    uint8_t debug_overlay_mask;
    uint8_t pivot;
    uint8_t sampler;
} PotrebyVisualProfile;

typedef struct PotrebyVisualAtlasPage {
    uint32_t width;
    uint32_t height;
    uint32_t texture_set_id;
    uint16_t mip_levels;
    uint8_t pixel_format;
    uint8_t alpha_mode;
} PotrebyVisualAtlasPage;

typedef struct PotrebyVisualSpriteFrame {
    uint16_t page_index;
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint16_t pivot_x;
    uint16_t pivot_y;
    uint8_t padding_px;
    uint8_t palette_index;
    uint8_t sampler;
    uint8_t mip_safe;
    uint8_t edge_extruded_mip_levels;
    uint8_t reserved[3];
} PotrebyVisualSpriteFrame;

typedef struct PotrebyVisualAnimationContract {
    uint16_t frame_count;
    uint16_t logic_rate_hz;
    uint16_t visual_startup_frames;
    uint16_t visual_active_frames;
    uint16_t visual_recovery_frames;
    uint16_t combat_startup_ticks;
    uint16_t combat_active_ticks;
    uint16_t combat_recovery_ticks;
    uint16_t clip_startup_ticks;
    uint16_t clip_active_ticks;
    uint16_t clip_recovery_ticks;
    uint8_t has_anticipation;
    uint8_t has_active_contact_event;
    uint8_t has_follow_through;
    uint8_t mirror_policy;
} PotrebyVisualAnimationContract;

typedef struct PotrebyVisualVfxContract {
    uint16_t flash_alpha_permille;
    uint16_t screen_shake_amplitude_px;
    uint16_t screen_shake_duration_frames;
    uint8_t fighter_occlusion_frames;
    uint8_t reduced_flash_supported;
    uint8_t reduced_shake_supported;
    uint8_t isolated_super_layer;
    uint8_t text_bloom_enabled;
} PotrebyVisualVfxContract;

typedef struct PotrebyVisualException {
    uint32_t rule_id;
    uint64_t expires_at_unix;
    uint8_t approved;
    char owner[48];
    char approver[48];
    char justification[160];
    char evidence_ref[96];
} PotrebyVisualException;

PotrebyVisualStatus potreby_visual_profile_default(PotrebyVisualProfile *profile_out);
PotrebyVisualStatus potreby_visual_profile_validate(const PotrebyVisualProfile *profile);
uint32_t potreby_visual_standard_rule_count(void);

PotrebyVisualStatus potreby_visual_atlas_validate(
    const PotrebyVisualAtlasPage *pages,
    size_t page_count,
    const PotrebyVisualSpriteFrame *frames,
    size_t frame_count,
    uint8_t palette_count
);

PotrebyVisualStatus potreby_visual_animation_validate(
    const PotrebyVisualAnimationContract *animation
);

PotrebyVisualStatus potreby_visual_vfx_validate(
    const PotrebyVisualVfxContract *vfx
);

PotrebyVisualStatus potreby_visual_exception_validate(
    const PotrebyVisualException *exception_record
);

const char *potreby_visual_status_name(PotrebyVisualStatus status);

#ifdef __cplusplus
}
#endif

#endif
