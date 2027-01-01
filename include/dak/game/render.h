#ifndef DAK_GAME_RENDER_H
#define DAK_GAME_RENDER_H

#include "dak/game/animation.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_RENDER_ABI_MAJOR 1U
#define DAK_GAME_RENDER_ABI_MINOR 0U
#define DAK_GAME_RENDER_Q16_ONE INT32_C(65536)

typedef enum DakGameRenderBlend {
    DAK_RENDER_OPAQUE = 0,
    DAK_RENDER_PREMULTIPLIED = 1,
    DAK_RENDER_ADDITIVE = 2,
    DAK_RENDER_MULTIPLY = 3,
    DAK_RENDER_SCREEN = 4
} DakGameRenderBlend;

typedef enum DakGameRenderSampler {
    DAK_RENDER_NEAREST = 0,
    DAK_RENDER_LINEAR = 1,
    DAK_RENDER_LINEAR_MIPMAP = 2
} DakGameRenderSampler;

typedef enum DakGameRenderPixelFormat {
    DAK_RENDER_PIXEL_RGBA8 = 0,
    DAK_RENDER_PIXEL_INDEX8 = 1
} DakGameRenderPixelFormat;

typedef enum DakGameRenderAlpha {
    DAK_RENDER_ALPHA_OPAQUE = 0,
    DAK_RENDER_ALPHA_PREMULTIPLIED = 1
} DakGameRenderAlpha;

enum {
    DAK_RENDER_FRAME_PIXEL_ART = UINT32_C(1) << 0,
    DAK_RENDER_FRAME_MIP_SAFE = UINT32_C(1) << 1,
    DAK_RENDER_SPRITE_PIXEL_ART = UINT32_C(1) << 0,
    DAK_RENDER_SPRITE_PIXEL_SNAP = UINT32_C(1) << 1,
    DAK_RENDER_SPRITE_FLIP_X = UINT32_C(1) << 2,
    DAK_RENDER_SPRITE_FLIP_Y = UINT32_C(1) << 3,
    DAK_RENDER_SPRITE_HAS_SUPPORT = UINT32_C(1) << 4,
    DAK_RENDER_INSTANCE_PIXEL_SNAP = UINT16_C(1) << 0,
    DAK_RENDER_INSTANCE_FLIP_X = UINT16_C(1) << 1,
    DAK_RENDER_INSTANCE_FLIP_Y = UINT16_C(1) << 2,
    DAK_RENDER_INSTANCE_PLACEHOLDER = UINT16_C(1) << 15
};

typedef struct DakGameRenderPage {
    uint32_t page_id;
    uint32_t texture_set_id;
    uint32_t texture_layer;
    uint32_t width;
    uint32_t height;
    uint16_t mip_levels;
    uint16_t alpha_mode;
    uint16_t pixel_format;
    uint32_t resident;
} DakGameRenderPage;

typedef struct DakGameRenderFrame {
    uint64_t asset_id;
    uint32_t page_id;
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    uint32_t extrusion_pixels;
    uint32_t flags;
    uint32_t palette_id;
    int32_t pivot_x_q16;
    int32_t pivot_y_q16;
} DakGameRenderFrame;

typedef struct DakGameRenderCatalog {
    const DakGameRenderFrame *frames;
    size_t frame_count;
    const DakGameRenderPage *pages;
    size_t page_count;
    uint64_t fallback_asset_id;
} DakGameRenderCatalog;

typedef struct DakGameRenderSprite {
    uint64_t asset_id;
    int32_t world_x_q16;
    int32_t world_y_q16;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
    int32_t rotation_turns_q16;
    int32_t offset_x_q16;
    int32_t offset_y_q16;
    int32_t local_scale_x_q16;
    int32_t local_scale_y_q16;
    int32_t local_rotation_turns_q16;
    int32_t support_x_q16;
    int32_t support_y_q16;
    int32_t draw_offset_x_q16;
    int32_t draw_offset_y_q16;
    int32_t layer;
    int32_t depth_q16; /* larger values are farther away */
    uint32_t tint_argb;
    uint32_t palette_id;
    uint32_t flags;
    uint16_t blend_mode;
    uint16_t sampler;
    uint64_t stable_order;
} DakGameRenderSprite;

typedef struct DakGameRenderConfig {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t allow_unknown_placeholder;
    uint32_t reserved;
} DakGameRenderConfig;

typedef struct DakGameRenderSortKey {
    size_t source_index;
    size_t resolved_frame_index;
    size_t resolved_page_index;
    uint32_t placeholder;
    uint32_t texture_set_id;
    uint16_t blend_mode;
    uint16_t sampler;
    uint16_t pass;
    uint16_t reserved;
    int32_t layer; /* lower layers are submitted first (background to foreground) */
    int32_t depth_q16; /* larger values are farther away within a layer */
    uint64_t stable_order;
} DakGameRenderSortKey;

typedef struct DakGameSpriteInstance {
    uint64_t asset_id;
    uint64_t resolved_asset_id;
    uint32_t texture_set_id;
    uint32_t texture_layer;
    int32_t u0_q16;
    int32_t v0_q16;
    int32_t u1_q16;
    int32_t v1_q16;
    int32_t width_q16;
    int32_t height_q16;
    int32_t world_x_q16;
    int32_t world_y_q16;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
    int32_t rotation_turns_q16;
    int32_t offset_x_q16;
    int32_t offset_y_q16;
    int32_t local_scale_x_q16;
    int32_t local_scale_y_q16;
    int32_t local_rotation_turns_q16;
    int32_t pivot_x_q16;
    int32_t pivot_y_q16;
    int32_t support_x_q16;
    int32_t support_y_q16;
    int32_t draw_offset_x_q16;
    int32_t draw_offset_y_q16;
    int32_t depth_q16;
    int32_t layer;
    uint32_t tint_argb;
    uint32_t palette_id;
    uint16_t blend_mode;
    uint16_t sampler;
    uint16_t flags;
    uint16_t reserved;
} DakGameSpriteInstance;

typedef struct DakGameRenderBatch {
    size_t first_instance;
    size_t instance_count;
    uint32_t texture_set_id;
    uint16_t blend_mode;
    uint16_t sampler;
    uint16_t pass;
    uint16_t reserved;
} DakGameRenderBatch;

typedef struct DakGameRenderReport {
    uint32_t struct_size;
    size_t required_instances;
    size_t required_sort_keys;
    size_t required_batches;
    size_t instance_count;
    size_t batch_count;
    size_t placeholder_count;
    size_t opaque_count;
    size_t translucent_count;
} DakGameRenderReport;

/* Expands one animation pose into a base sprite plus optional layered parts. */
DakGameStatus dak_game_render_expand_pose(
    const DakGameRenderSprite *actor,
    const DakGameAnimationPose *pose,
    DakGameRenderSprite *output,
    size_t output_capacity,
    size_t *required_count_out
);

DakGameStatus dak_game_render_catalog_validate(const DakGameRenderCatalog *catalog);

/*
 * Builds sorted GPU instance data without allocation or locks. Sort, scratch,
 * instance and batch buffers are owned and sized by the caller.
 */
DakGameStatus dak_game_render_build_frame(
    const DakGameRenderCatalog *catalog,
    const DakGameRenderConfig *config,
    const DakGameRenderSprite *sprites,
    size_t sprite_count,
    DakGameRenderSortKey *sort_keys,
    size_t sort_capacity,
    DakGameRenderSortKey *sort_scratch,
    size_t scratch_capacity,
    DakGameSpriteInstance *instances,
    size_t instance_capacity,
    DakGameRenderBatch *batches,
    size_t batch_capacity,
    DakGameRenderReport *report_out
);

#ifdef __cplusplus
}
#endif

#endif
