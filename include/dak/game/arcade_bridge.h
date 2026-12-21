#ifndef DAK_GAME_ARCADE_BRIDGE_H
#define DAK_GAME_ARCADE_BRIDGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ARCADE_FRAME_ABI_MAJOR 1U
#define DAK_ARCADE_FRAME_ABI_MINOR 0U
#define DAK_ARCADE_PIXEL_ARGB8888 1U
#define DAK_ARCADE_MAX_WIDTH 1280U
#define DAK_ARCADE_MAX_HEIGHT 720U
#define DAK_ARCADE_MAX_FRAME_BYTES (4U * 1024U * 1024U)

typedef enum DakArcadeStatus {
    DAK_ARCADE_OK = 0,
    DAK_ARCADE_INVALID_ARGUMENT,
    DAK_ARCADE_ABI_MISMATCH,
    DAK_ARCADE_UNSUPPORTED_FORMAT,
    DAK_ARCADE_BUFFER_TOO_SMALL,
    DAK_ARCADE_DIMENSION_LIMIT
} DakArcadeStatus;

typedef struct DakArcadeFrameView {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t pixel_format;
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    uint32_t capacity_bytes;
    const uint32_t *pixels;
} DakArcadeFrameView;

typedef struct DakArcadeFrameBuffer {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t pixel_format;
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    uint32_t capacity_bytes;
    uint32_t *pixels;
} DakArcadeFrameBuffer;

const char *dak_arcade_status_name(DakArcadeStatus status);
DakArcadeStatus dak_arcade_frame_copy(
    const DakArcadeFrameView *source,
    DakArcadeFrameBuffer *destination
);
DakArcadeStatus dak_arcade_frame_digest(
    const DakArcadeFrameView *frame,
    uint64_t *digest_out
);

#ifdef __cplusplus
}
#endif

#endif
