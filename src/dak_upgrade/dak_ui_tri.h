#ifndef DAK_UI_TRI_H
#define DAK_UI_TRI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_COL_WHITE  UINT32_C(0xffffffff)
#define DAK_COL_YELLOW UINT32_C(0xffffd600)
#define DAK_COL_BLACK  UINT32_C(0xff0d0d0d)

typedef struct DakSurface {
    uint32_t *pixels;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
} DakSurface;

typedef enum DakSurfaceStatus {
    DAK_SURFACE_OK = 0,
    DAK_SURFACE_INVALID_ARGUMENT = -1,
    DAK_SURFACE_INVALID_GEOMETRY = -2,
    DAK_SURFACE_SIZE_OVERFLOW = -3
} DakSurfaceStatus;

DakSurfaceStatus dak_surf_validate(const DakSurface *surface);
DakSurfaceStatus dak_surf_clear(DakSurface *surface, uint32_t argb);
DakSurfaceStatus dak_surf_frame_2px(
    DakSurface *surface,
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height,
    uint32_t fill_argb,
    uint32_t border_argb
);

#ifdef __cplusplus
}
#endif

#endif
