#ifndef DAK_GAME_SPRITE_RENDERER_H
#define DAK_GAME_SPRITE_RENDERER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SPRITE_RENDERER_ABI_MAJOR 1U
#define DAK_SPRITE_RENDERER_ABI_MINOR 0U
#define DAK_SPRITE_RENDERER_MAX_PAGES 256U
#define DAK_SPRITE_RENDERER_MAX_TEXTURE_DIMENSION 16384U
#define DAK_SPRITE_RENDERER_MAX_PAGE_BYTES (UINT64_C(256) * UINT64_C(1024) * UINT64_C(1024))
#define DAK_SPRITE_RENDERER_MAX_INSTANCES 65536U
#define DAK_SPRITE_RENDERER_MAX_CLIP_FRAMES 4096U
#define DAK_SPRITE_RENDERER_MAX_SCALE_Q16 (INT32_C(16) * INT32_C(65536))
#define DAK_SPRITE_RENDERER_Q16_ONE INT32_C(65536)

typedef enum DakSpriteStatus {
    DAK_SPRITE_OK = 0,
    DAK_SPRITE_INVALID_ARGUMENT,
    DAK_SPRITE_ABI_MISMATCH,
    DAK_SPRITE_NOT_INITIALIZED,
    DAK_SPRITE_CAPACITY,
    DAK_SPRITE_DUPLICATE_PAGE,
    DAK_SPRITE_PAGE_NOT_FOUND,
    DAK_SPRITE_STALE_PAGE,
    DAK_SPRITE_INVALID_ATLAS,
    DAK_SPRITE_INVALID_CLIP,
    DAK_SPRITE_BUFFER_TOO_SMALL
} DakSpriteStatus;

typedef enum DakSpritePlaybackMode {
    DAK_SPRITE_PLAY_ONCE = 0,
    DAK_SPRITE_PLAY_LOOP = 1,
    DAK_SPRITE_PLAY_PING_PONG = 2
} DakSpritePlaybackMode;

/*
 * Pixel contract: source atlas pages and destination targets use premultiplied
 * ARGB8888. Every stored RGB channel must already be multiplied by alpha.
 * Pixel-art rendering uses nearest-neighbour sampling only; no neighbouring
 * atlas texels are sampled.
 */
typedef struct DakSpriteAtlasPage {
    uint64_t page_id;
    uint32_t generation;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_bytes;
    uint64_t buffer_bytes;
    const uint32_t *pixels;
    uint32_t active;
} DakSpriteAtlasPage;

typedef struct DakSpriteFrame {
    uint64_t page_id;
    uint32_t page_generation;
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    uint32_t duration_us;
    int32_t pivot_x_q16;
    int32_t pivot_y_q16;
} DakSpriteFrame;

typedef struct DakSpriteClip {
    uint64_t asset_id;
    uint32_t first_frame;
    uint32_t frame_count;
    uint64_t duration_us;
    uint32_t playback_mode;
    uint32_t reserved;
} DakSpriteClip;

/* x/y are the world-space pivot position. Positive Q16.16 scales are required. */
typedef struct DakSpriteInstance {
    uint64_t asset_id;
    int32_t x_q16;
    int32_t y_q16;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
    int32_t layer;
    uint32_t tint_argb;
    uint64_t start_time_us;
    uint32_t playback_rate_q16;
    uint32_t flags;
} DakSpriteInstance;

typedef struct DakSpriteTarget {
    uint32_t *pixels;
    uint64_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_bytes;
} DakSpriteTarget;

typedef struct DakSpriteRendererConfig {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    DakSpriteAtlasPage *pages;
    uint32_t page_capacity;
    const DakSpriteFrame *frames;
    uint32_t frame_count;
    const DakSpriteClip *clips;
    uint32_t clip_count;
    uint32_t *sort_order;
    uint32_t *sort_scratch;
    uint32_t sort_capacity;
} DakSpriteRendererConfig;

typedef struct DakSpriteRenderStats {
    uint32_t struct_size;
    uint32_t submitted_instances;
    uint32_t drawn_instances;
    uint32_t skipped_instances;
    uint32_t atlas_page_switches;
    uint64_t covered_pixels;
} DakSpriteRenderStats;

/* Caller-owned state and scratch memory; no renderer call allocates or locks. */
typedef struct DakSpriteRenderer {
    uint32_t struct_size;
    uint32_t initialized;
    DakSpriteAtlasPage *pages;
    uint32_t page_capacity;
    const DakSpriteFrame *frames;
    uint32_t frame_count;
    const DakSpriteClip *clips;
    uint32_t clip_count;
    uint32_t *sort_order;
    uint32_t *sort_scratch;
    uint32_t sort_capacity;
} DakSpriteRenderer;

const char *dak_sprite_status_name(DakSpriteStatus status);

DakSpriteStatus dak_sprite_renderer_init(
    DakSpriteRenderer *renderer,
    const DakSpriteRendererConfig *config
);
DakSpriteStatus dak_sprite_renderer_shutdown(DakSpriteRenderer *renderer);

/* Register, replace with a strictly newer generation, or unload at frame boundaries. */
DakSpriteStatus dak_sprite_atlas_page_register(
    DakSpriteRenderer *renderer,
    const DakSpriteAtlasPage *page
);
DakSpriteStatus dak_sprite_atlas_page_unload(
    DakSpriteRenderer *renderer,
    uint64_t page_id,
    uint32_t generation
);

/*
 * Draw a complete sprite list into a caller-owned premultiplied ARGB target.
 * The input is stably ordered by layer, then y, then original submission order.
 * Missing or stale streamed pages are skipped and counted; malformed call
 * arguments fail before any pixels are changed.
 */
DakSpriteStatus dak_sprite_renderer_render(
    DakSpriteRenderer *renderer,
    const DakSpriteTarget *target,
    const DakSpriteInstance *instances,
    uint32_t instance_count,
    uint64_t now_us,
    DakSpriteRenderStats *stats_out
);

#ifdef __cplusplus
}
#endif

#endif
