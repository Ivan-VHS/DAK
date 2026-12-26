#include "dak/desktop/desktop_core.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static size_t bounded_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return maximum;
    while (length < maximum && text[length] != '\0') ++length;
    return length;
}

static bool framebuffer_valid(const dak_desktop_framebuffer *target)
{
    return target != NULL && target->pixels != NULL &&
        target->width > 0u && target->height > 0u &&
        target->width <= DAK_DESKTOP_MAX_DIMENSION &&
        target->height <= DAK_DESKTOP_MAX_DIMENSION &&
        target->stride_pixels >= target->width &&
        (size_t)target->stride_pixels <= SIZE_MAX / (size_t)target->height;
}

static uint32_t blend_pixel(uint32_t destination, uint32_t source)
{
    const uint32_t alpha = (source >> 24u) & 0xffu;
    const uint32_t inverse = 255u - alpha;
    const uint32_t sr = (source >> 16u) & 0xffu;
    const uint32_t sg = (source >> 8u) & 0xffu;
    const uint32_t sb = source & 0xffu;
    const uint32_t dr = (destination >> 16u) & 0xffu;
    const uint32_t dg = (destination >> 8u) & 0xffu;
    const uint32_t db = destination & 0xffu;
    const uint32_t r = (sr * alpha + dr * inverse + 127u) / 255u;
    const uint32_t g = (sg * alpha + dg * inverse + 127u) / 255u;
    const uint32_t b = (sb * alpha + db * inverse + 127u) / 255u;
    const uint32_t out_a = alpha + (((destination >> 24u) & 0xffu) * inverse + 127u) / 255u;
    return (out_a << 24u) | (r << 16u) | (g << 8u) | b;
}

static uint32_t scale_alpha(uint32_t argb, uint8_t opacity)
{
    const uint32_t alpha = ((argb >> 24u) & 0xffu) * (uint32_t)opacity / 255u;
    return (argb & UINT32_C(0x00ffffff)) | (alpha << 24u);
}

bool dak_desktop_rect_valid(const dak_desktop_rect *rect)
{
    return rect != NULL && rect->width > 0 && rect->height > 0 &&
        rect->width <= (int32_t)DAK_DESKTOP_MAX_DIMENSION &&
        rect->height <= (int32_t)DAK_DESKTOP_MAX_DIMENSION;
}

bool dak_desktop_rect_intersect(const dak_desktop_rect *a,
                                const dak_desktop_rect *b,
                                dak_desktop_rect *out)
{
    int64_t left;
    int64_t top;
    int64_t right;
    int64_t bottom;
    if (out == NULL || !dak_desktop_rect_valid(a) || !dak_desktop_rect_valid(b)) {
        return false;
    }
    left = a->x > b->x ? a->x : b->x;
    top = a->y > b->y ? a->y : b->y;
    {
        const int64_t ar = (int64_t)a->x + a->width;
        const int64_t br = (int64_t)b->x + b->width;
        const int64_t ab = (int64_t)a->y + a->height;
        const int64_t bb = (int64_t)b->y + b->height;
        right = ar < br ? ar : br;
        bottom = ab < bb ? ab : bb;
    }
    if (right <= left || bottom <= top) return false;
    if (left < INT32_MIN || left > INT32_MAX || top < INT32_MIN ||
        top > INT32_MAX || right - left > INT32_MAX || bottom - top > INT32_MAX) {
        return false;
    }
    out->x = (int32_t)left;
    out->y = (int32_t)top;
    out->width = (int32_t)(right - left);
    out->height = (int32_t)(bottom - top);
    return true;
}

dak_desktop_status dak_renderer_fill_rect(dak_desktop_framebuffer *target,
                                           dak_desktop_rect rect,
                                           uint32_t argb)
{
    const dak_desktop_rect viewport = {0, 0,
        target != NULL ? (int32_t)target->width : 0,
        target != NULL ? (int32_t)target->height : 0};
    dak_desktop_rect clipped;
    if (!framebuffer_valid(target) || !dak_desktop_rect_valid(&rect)) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (!dak_desktop_rect_intersect(&rect, &viewport, &clipped)) return DAK_DESKTOP_OK;
    for (int32_t y = clipped.y; y < clipped.y + clipped.height; ++y) {
        uint32_t *row = target->pixels + (size_t)y * target->stride_pixels;
        for (int32_t x = clipped.x; x < clipped.x + clipped.width; ++x) {
            row[(uint32_t)x] = argb;
        }
    }
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_renderer_blend_rect(dak_desktop_framebuffer *target,
                                            dak_desktop_rect rect,
                                            uint32_t argb)
{
    const dak_desktop_rect viewport = {0, 0,
        target != NULL ? (int32_t)target->width : 0,
        target != NULL ? (int32_t)target->height : 0};
    dak_desktop_rect clipped;
    if (!framebuffer_valid(target) || !dak_desktop_rect_valid(&rect)) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (((argb >> 24u) & 0xffu) == 0u) return DAK_DESKTOP_OK;
    if (((argb >> 24u) & 0xffu) == 255u) {
        return dak_renderer_fill_rect(target, rect, argb);
    }
    if (!dak_desktop_rect_intersect(&rect, &viewport, &clipped)) return DAK_DESKTOP_OK;
    for (int32_t y = clipped.y; y < clipped.y + clipped.height; ++y) {
        uint32_t *row = target->pixels + (size_t)y * target->stride_pixels;
        for (int32_t x = clipped.x; x < clipped.x + clipped.width; ++x) {
            row[(uint32_t)x] = blend_pixel(row[(uint32_t)x], argb);
        }
    }
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_renderer_draw_line(dak_desktop_framebuffer *target,
                                           int32_t x0, int32_t y0,
                                           int32_t x1, int32_t y1,
                                           uint32_t argb)
{
    int64_t dx;
    int64_t dy;
    int64_t sx;
    int64_t sy;
    int64_t error;
    uint64_t steps = 0u;
    if (!framebuffer_valid(target)) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (x0 < -65536 || x0 > 65536 || x1 < -65536 || x1 > 65536 ||
        y0 < -65536 || y0 > 65536 || y1 < -65536 || y1 > 65536) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    dx = x1 >= x0 ? (int64_t)x1 - x0 : (int64_t)x0 - x1;
    dy = y1 >= y0 ? (int64_t)y0 - y1 : (int64_t)y1 - y0;
    sx = x0 < x1 ? 1 : -1;
    sy = y0 < y1 ? 1 : -1;
    error = dx + dy;
    for (;;) {
        if (x0 >= 0 && y0 >= 0 &&
            (uint32_t)x0 < target->width && (uint32_t)y0 < target->height) {
            uint32_t *pixel = target->pixels +
                (size_t)(uint32_t)y0 * target->stride_pixels + (uint32_t)x0;
            *pixel = blend_pixel(*pixel, argb);
        }
        if (x0 == x1 && y0 == y1) break;
        if (++steps > 131072u) return DAK_DESKTOP_OVERFLOW;
        {
            const int64_t twice = 2 * error;
            if (twice >= dy) { error += dy; x0 = (int32_t)((int64_t)x0 + sx); }
            if (twice <= dx) { error += dx; y0 = (int32_t)((int64_t)y0 + sy); }
        }
    }
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_renderer_draw_triangle(dak_desktop_framebuffer *target,
                                               float x0, float y0, float z0,
                                               float x1, float y1, float z1,
                                               float x2, float y2, float z2,
                                               uint32_t argb,
                                               float *depth,
                                               uint32_t depth_stride)
{
    double area;
    double min_x;
    double max_x;
    double min_y;
    double max_y;
    int32_t first_x;
    int32_t last_x;
    int32_t first_y;
    int32_t last_y;
    if (!framebuffer_valid(target) || depth == NULL || depth_stride < target->width ||
        !isfinite(x0) || !isfinite(y0) || !isfinite(z0) ||
        !isfinite(x1) || !isfinite(y1) || !isfinite(z1) ||
        !isfinite(x2) || !isfinite(y2) || !isfinite(z2) ||
        (size_t)depth_stride > SIZE_MAX / (size_t)target->height ||
        fabs((double)x0) > 65536.0 || fabs((double)y0) > 65536.0 ||
        fabs((double)x1) > 65536.0 || fabs((double)y1) > 65536.0 ||
        fabs((double)x2) > 65536.0 || fabs((double)y2) > 65536.0 ||
        z0 < 0.0f || z0 > 1.0f || z1 < 0.0f || z1 > 1.0f ||
        z2 < 0.0f || z2 > 1.0f) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    area = ((double)x1 - x0) * ((double)y2 - y0) -
           ((double)y1 - y0) * ((double)x2 - x0);
    if (fabs(area) < 1.0e-12) return DAK_DESKTOP_INVALID_ARGUMENT;

    min_x = fmin((double)x0, fmin((double)x1, (double)x2));
    max_x = fmax((double)x0, fmax((double)x1, (double)x2));
    min_y = fmin((double)y0, fmin((double)y1, (double)y2));
    max_y = fmax((double)y0, fmax((double)y1, (double)y2));
    if (max_x < 0.0 || max_y < 0.0 ||
        min_x >= (double)target->width || min_y >= (double)target->height) {
        return DAK_DESKTOP_OK;
    }
    first_x = (int32_t)fmax(0.0, floor(min_x));
    last_x = (int32_t)fmin((double)target->width - 1.0, ceil(max_x));
    first_y = (int32_t)fmax(0.0, floor(min_y));
    last_y = (int32_t)fmin((double)target->height - 1.0, ceil(max_y));

    for (int32_t y = first_y; y <= last_y; ++y) {
        for (int32_t x = first_x; x <= last_x; ++x) {
            const double px = (double)x + 0.5;
            const double py = (double)y + 0.5;
            const double w0 = (((double)x1 - px) * ((double)y2 - py) -
                               ((double)y1 - py) * ((double)x2 - px)) / area;
            const double w1 = (((double)x2 - px) * ((double)y0 - py) -
                               ((double)y2 - py) * ((double)x0 - px)) / area;
            const double w2 = 1.0 - w0 - w1;
            if (w0 >= 0.0 && w1 >= 0.0 && w2 >= 0.0) {
                const float z = (float)(w0 * z0 + w1 * z1 + w2 * z2);
                const size_t depth_index = (size_t)(uint32_t)y * depth_stride + (uint32_t)x;
                const size_t pixel_index = (size_t)(uint32_t)y * target->stride_pixels + (uint32_t)x;
                if (z < depth[depth_index]) {
                    depth[depth_index] = z;
                    target->pixels[pixel_index] = blend_pixel(target->pixels[pixel_index], argb);
                }
            }
        }
    }
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_font_blit_glyph(dak_desktop_framebuffer *target,
                                        int32_t x, int32_t y,
                                        uint32_t width, uint32_t height,
                                        uint32_t glyph_stride,
                                        const uint8_t *coverage,
                                        uint32_t foreground_argb)
{
    if (!framebuffer_valid(target) || coverage == NULL || width == 0u ||
        height == 0u || width > DAK_DESKTOP_MAX_DIMENSION ||
        height > DAK_DESKTOP_MAX_DIMENSION || glyph_stride < width ||
        (size_t)glyph_stride > SIZE_MAX / (size_t)height) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    for (uint32_t gy = 0u; gy < height; ++gy) {
        const int64_t py = (int64_t)y + gy;
        if (py < 0 || py >= target->height) continue;
        for (uint32_t gx = 0u; gx < width; ++gx) {
            const int64_t px = (int64_t)x + gx;
            const uint8_t alpha = coverage[(size_t)gy * glyph_stride + gx];
            if (px < 0 || px >= target->width || alpha == 0u) continue;
            {
                const uint32_t source_alpha =
                    ((foreground_argb >> 24u) & 0xffu) * (uint32_t)alpha / 255u;
                const uint32_t source = (foreground_argb & UINT32_C(0x00ffffff)) |
                    (source_alpha << 24u);
                uint32_t *pixel = target->pixels +
                    (size_t)(uint32_t)py * target->stride_pixels + (uint32_t)px;
                *pixel = blend_pixel(*pixel, source);
            }
        }
    }
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_compositor_init(dak_compositor *compositor)
{
    if (compositor == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)memset(compositor, 0, sizeof(*compositor));
    compositor->abi_version = DAK_DESKTOP_CORE_ABI;
    compositor->generation = 1u;
    compositor->initialized = true;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_compositor_compose(dak_compositor *compositor,
                                           dak_desktop_framebuffer *target,
                                           const dak_desktop_surface *surfaces,
                                           size_t surface_count,
                                           dak_desktop_rect damage)
{
    const dak_desktop_rect viewport = {0, 0,
        target != NULL ? (int32_t)target->width : 0,
        target != NULL ? (int32_t)target->height : 0};
    dak_desktop_rect dirty;
    uint32_t seen_ids[DAK_DESKTOP_MAX_SURFACES];
    if (compositor == NULL || !compositor->initialized ||
        compositor->abi_version != DAK_DESKTOP_CORE_ABI ||
        !framebuffer_valid(target) || !dak_desktop_rect_valid(&damage) ||
        (surface_count != 0u && surfaces == NULL) ||
        surface_count > DAK_DESKTOP_MAX_SURFACES) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (compositor->frames_composed == UINT64_MAX) return DAK_DESKTOP_OVERFLOW;
    if (!dak_desktop_rect_intersect(&damage, &viewport, &dirty)) return DAK_DESKTOP_OK;
    for (size_t i = 0u; i < surface_count; ++i) {
        const dak_desktop_surface *surface = &surfaces[i];
        if (surface->surface_id == 0u || surface->generation == 0u ||
            !dak_desktop_rect_valid(&surface->bounds) || surface->pixels == NULL ||
            surface->stride_pixels < (uint32_t)surface->bounds.width ||
            (size_t)surface->stride_pixels > SIZE_MAX / (size_t)surface->bounds.height) {
            return DAK_DESKTOP_INVALID_ARGUMENT;
        }
        for (size_t j = 0u; j < i; ++j) {
            if (seen_ids[j] == surface->surface_id) return DAK_DESKTOP_INVALID_ARGUMENT;
        }
        seen_ids[i] = surface->surface_id;
    }
    (void)dak_renderer_fill_rect(target, dirty, UINT32_C(0xff000000));
    for (size_t i = 0u; i < surface_count; ++i) {
        const dak_desktop_surface *surface = &surfaces[i];
        dak_desktop_rect clip;
        if (!surface->visible || surface->opacity == 0u ||
            !dak_desktop_rect_intersect(&surface->bounds, &dirty, &clip)) continue;
        for (int32_t y = clip.y; y < clip.y + clip.height; ++y) {
            const uint32_t source_y = (uint32_t)((int64_t)y - surface->bounds.y);
            const uint32_t *source_row = surface->pixels +
                (size_t)source_y * surface->stride_pixels;
            uint32_t *destination_row = target->pixels +
                (size_t)(uint32_t)y * target->stride_pixels;
            for (int32_t x = clip.x; x < clip.x + clip.width; ++x) {
                const uint32_t source_x = (uint32_t)((int64_t)x - surface->bounds.x);
                const uint32_t source = scale_alpha(source_row[source_x], surface->opacity);
                const uint32_t destination = destination_row[(uint32_t)x];
                destination_row[(uint32_t)x] = blend_pixel(destination, source);
            }
        }
    }
    compositor->damage = dirty;
    ++compositor->frames_composed;
    return DAK_DESKTOP_OK;
}

static dak_desktop_window *window_find_mutable(dak_window_manager *manager,
                                                uint32_t window_id)
{
    if (manager == NULL || window_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_WINDOWS; ++i) {
        if (manager->windows[i].alive && manager->windows[i].id == window_id) {
            return &manager->windows[i];
        }
    }
    return NULL;
}

const dak_desktop_window *dak_window_find(const dak_window_manager *manager,
                                           uint32_t window_id)
{
    if (manager == NULL || !manager->initialized || window_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_WINDOWS; ++i) {
        if (manager->windows[i].alive && manager->windows[i].id == window_id) {
            return &manager->windows[i];
        }
    }
    return NULL;
}

static dak_desktop_status window_owner_check(dak_desktop_window *window,
                                              uint32_t caller_process)
{
    if (window == NULL) return DAK_DESKTOP_NOT_FOUND;
    if (caller_process == 0u || window->owner_process != caller_process) {
        return DAK_DESKTOP_PERMISSION_DENIED;
    }
    return DAK_DESKTOP_OK;
}

static void window_clear_focus(dak_window_manager *manager)
{
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_WINDOWS; ++i) {
        manager->windows[i].focused = false;
    }
    manager->focused_id = 0u;
}

dak_desktop_status dak_window_manager_init(dak_window_manager *manager)
{
    if (manager == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)memset(manager, 0, sizeof(*manager));
    manager->next_id = 1u;
    manager->next_generation = 1u;
    manager->active_workspace = 0u;
    manager->initialized = true;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_window_create(dak_window_manager *manager,
                                      uint32_t owner_process,
                                      uint32_t workspace,
                                      dak_desktop_rect bounds,
                                      uint32_t *window_id)
{
    dak_desktop_window *slot = NULL;
    if (manager == NULL || !manager->initialized || owner_process == 0u ||
        window_id == NULL || !dak_desktop_rect_valid(&bounds)) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (manager->next_id == 0u || manager->next_id == UINT32_MAX ||
        manager->next_generation == 0u || manager->next_generation == UINT32_MAX) {
        return DAK_DESKTOP_OVERFLOW;
    }
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_WINDOWS; ++i) {
        if (!manager->windows[i].alive) { slot = &manager->windows[i]; break; }
    }
    if (slot == NULL) return DAK_DESKTOP_CAPACITY;
    (void)memset(slot, 0, sizeof(*slot));
    slot->id = manager->next_id++;
    slot->generation = manager->next_generation++;
    slot->owner_process = owner_process;
    slot->workspace = workspace;
    slot->z_order = slot->generation;
    slot->bounds = bounds;
    slot->state = DAK_WINDOW_NORMAL;
    slot->alive = true;
    *window_id = slot->id;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_window_focus(dak_window_manager *manager,
                                     uint32_t caller_process,
                                     uint32_t window_id)
{
    dak_desktop_window *window;
    dak_desktop_status status;
    if (manager == NULL || !manager->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    window = window_find_mutable(manager, window_id);
    status = window_owner_check(window, caller_process);
    if (status != DAK_DESKTOP_OK) return status;
    if (window->workspace != manager->active_workspace ||
        window->state == DAK_WINDOW_MINIMIZED) return DAK_DESKTOP_INVALID_STATE;
    if (manager->next_generation == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    window_clear_focus(manager);
    window->focused = true;
    window->z_order = manager->next_generation++;
    manager->focused_id = window_id;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_window_move(dak_window_manager *manager,
                                    uint32_t caller_process,
                                    uint32_t window_id,
                                    int32_t x, int32_t y)
{
    dak_desktop_window *window;
    dak_desktop_status status;
    if (manager == NULL || !manager->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    window = window_find_mutable(manager, window_id);
    status = window_owner_check(window, caller_process);
    if (status != DAK_DESKTOP_OK) return status;
    window->bounds.x = x;
    window->bounds.y = y;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_window_resize(dak_window_manager *manager,
                                      uint32_t caller_process,
                                      uint32_t window_id,
                                      uint32_t width, uint32_t height)
{
    dak_desktop_window *window;
    dak_desktop_status status;
    if (manager == NULL || !manager->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (width == 0u || height == 0u || width > DAK_DESKTOP_MAX_DIMENSION ||
        height > DAK_DESKTOP_MAX_DIMENSION) return DAK_DESKTOP_INVALID_ARGUMENT;
    window = window_find_mutable(manager, window_id);
    status = window_owner_check(window, caller_process);
    if (status != DAK_DESKTOP_OK) return status;
    window->bounds.width = (int32_t)width;
    window->bounds.height = (int32_t)height;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_window_set_state(dak_window_manager *manager,
                                         uint32_t caller_process,
                                         uint32_t window_id,
                                         dak_window_state state)
{
    dak_desktop_window *window;
    dak_desktop_status status;
    if (manager == NULL || !manager->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (state < DAK_WINDOW_NORMAL || state > DAK_WINDOW_MAXIMIZED) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    window = window_find_mutable(manager, window_id);
    status = window_owner_check(window, caller_process);
    if (status != DAK_DESKTOP_OK) return status;
    window->state = state;
    if (state == DAK_WINDOW_MINIMIZED && window->focused) window_clear_focus(manager);
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_window_close(dak_window_manager *manager,
                                     uint32_t caller_process,
                                     uint32_t window_id)
{
    dak_desktop_window *window;
    dak_desktop_status status;
    if (manager == NULL || !manager->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    window = window_find_mutable(manager, window_id);
    status = window_owner_check(window, caller_process);
    if (status != DAK_DESKTOP_OK) return status;
    if (window->focused) window_clear_focus(manager);
    (void)memset(window, 0, sizeof(*window));
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_window_switch_workspace(dak_window_manager *manager,
                                                uint32_t workspace)
{
    dak_desktop_window *candidate = NULL;
    if (manager == NULL || !manager->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    window_clear_focus(manager);
    manager->active_workspace = workspace;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_WINDOWS; ++i) {
        dak_desktop_window *window = &manager->windows[i];
        if (!window->alive || window->workspace != workspace ||
            window->state == DAK_WINDOW_MINIMIZED) continue;
        if (candidate == NULL || window->z_order > candidate->z_order) candidate = window;
    }
    if (candidate != NULL) {
        candidate->focused = true;
        manager->focused_id = candidate->id;
    }
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_display_manager_init(dak_display_manager *manager,
                                              const dak_display_mode *modes,
                                              uint32_t mode_count,
                                              uint32_t initial_mode,
                                              dak_display_apply_mode_fn apply_mode,
                                              void *user_data)
{
    if (manager == NULL || modes == NULL || apply_mode == NULL ||
        mode_count == 0u || mode_count > DAK_DESKTOP_MAX_DISPLAY_MODES ||
        initial_mode >= mode_count) return DAK_DESKTOP_INVALID_ARGUMENT;
    for (uint32_t i = 0u; i < mode_count; ++i) {
        if (modes[i].width == 0u || modes[i].height == 0u ||
            modes[i].width > DAK_DESKTOP_MAX_DIMENSION ||
            modes[i].height > DAK_DESKTOP_MAX_DIMENSION ||
            modes[i].refresh_millihz < 1000u || modes[i].refresh_millihz > 1000000u) {
            return DAK_DESKTOP_INVALID_ARGUMENT;
        }
    }
    {
        const dak_desktop_status applied = apply_mode(user_data, &modes[initial_mode]);
        if (applied != DAK_DESKTOP_OK) return applied;
    }
    (void)memset(manager, 0, sizeof(*manager));
    memcpy(manager->modes, modes, (size_t)mode_count * sizeof(*modes));
    manager->mode_count = mode_count;
    manager->active_mode = initial_mode;
    manager->generation = 1u;
    manager->apply_mode = apply_mode;
    manager->user_data = user_data;
    manager->initialized = true;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_display_set_mode(dak_display_manager *manager,
                                          uint32_t mode_index)
{
    dak_desktop_status status;
    if (manager == NULL || !manager->initialized || manager->apply_mode == NULL) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (mode_index >= manager->mode_count) return DAK_DESKTOP_NOT_FOUND;
    if (mode_index == manager->active_mode) return DAK_DESKTOP_OK;
    if (manager->generation == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    status = manager->apply_mode(manager->user_data, &manager->modes[mode_index]);
    if (status != DAK_DESKTOP_OK) return status;
    manager->active_mode = mode_index;
    ++manager->generation;
    return DAK_DESKTOP_OK;
}

const dak_display_mode *dak_display_current_mode(const dak_display_manager *manager)
{
    if (manager == NULL || !manager->initialized ||
        manager->active_mode >= manager->mode_count) return NULL;
    return &manager->modes[manager->active_mode];
}

static uint8_t color_alpha(uint32_t color)
{
    return (uint8_t)(color >> 24u);
}

dak_desktop_status dak_theme_validate(const dak_desktop_theme *theme)
{
    const uint32_t colors[] = {
        theme != NULL ? theme->background : 0u,
        theme != NULL ? theme->surface : 0u,
        theme != NULL ? theme->text : 0u,
        theme != NULL ? theme->muted_text : 0u,
        theme != NULL ? theme->accent : 0u,
        theme != NULL ? theme->border : 0u,
        theme != NULL ? theme->warning : 0u,
        theme != NULL ? theme->error : 0u,
        theme != NULL ? theme->success : 0u
    };
    if (theme == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    for (size_t i = 0u; i < sizeof(colors) / sizeof(colors[0]); ++i) {
        if (color_alpha(colors[i]) != 255u) return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (theme->background == theme->text ||
        theme->surface == theme->text ||
        theme->accent == theme->background) return DAK_DESKTOP_INVALID_ARGUMENT;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_theme_init(dak_desktop_theme *active,
                                    const dak_desktop_theme *initial)
{
    dak_desktop_status status;
    if (active == NULL || initial == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    status = dak_theme_validate(initial);
    if (status != DAK_DESKTOP_OK) return status;
    *active = *initial;
    active->generation = 1u;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_theme_apply(dak_desktop_theme *active,
                                    const dak_desktop_theme *candidate)
{
    dak_desktop_theme next;
    dak_desktop_status status;
    if (active == NULL || candidate == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    status = dak_theme_validate(candidate);
    if (status != DAK_DESKTOP_OK) return status;
    if (active->generation == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    next = *candidate;
    next.generation = active->generation + 1u;
    *active = next;
    return DAK_DESKTOP_OK;
}

static uint32_t animation_ease(uint32_t progress, dak_animation_easing easing)
{
    const uint64_t one = UINT64_C(65536);
    const uint64_t p = progress;
    uint64_t value;
    switch (easing) {
        case DAK_ANIMATION_LINEAR:
            value = p;
            break;
        case DAK_ANIMATION_EASE_IN:
            value = (p * p) / one;
            break;
        case DAK_ANIMATION_EASE_OUT: {
            const uint64_t inverse = one - p;
            value = one - (inverse * inverse) / one;
            break;
        }
        case DAK_ANIMATION_EASE_IN_OUT:
            if (p < one / 2u) value = (2u * p * p) / one;
            else {
                const uint64_t inverse = one - p;
                value = one - (2u * inverse * inverse) / one;
            }
            break;
        default:
            return 0u;
    }
    return (uint32_t)value;
}

dak_desktop_status dak_animation_engine_init(dak_animation_engine *engine)
{
    if (engine == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)memset(engine, 0, sizeof(*engine));
    engine->next_id = 1u;
    engine->generation = 1u;
    engine->initialized = true;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_animation_start(dak_animation_engine *engine,
                                        int32_t from_q16, int32_t to_q16,
                                        uint32_t duration_ms,
                                        dak_animation_easing easing,
                                        uint32_t *animation_id)
{
    dak_animation *slot = NULL;
    if (engine == NULL || !engine->initialized || animation_id == NULL ||
        duration_ms == 0u || duration_ms > 3600000u ||
        easing < DAK_ANIMATION_LINEAR || easing > DAK_ANIMATION_EASE_IN_OUT) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (engine->next_id == 0u || engine->next_id == UINT32_MAX ||
        engine->generation == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_ANIMATIONS; ++i) {
        if (!engine->animations[i].active) { slot = &engine->animations[i]; break; }
    }
    if (slot == NULL) return DAK_DESKTOP_CAPACITY;
    (void)memset(slot, 0, sizeof(*slot));
    slot->id = engine->next_id++;
    slot->generation = engine->generation++;
    slot->from_q16 = from_q16;
    slot->to_q16 = to_q16;
    slot->current_q16 = from_q16;
    slot->duration_ms = duration_ms;
    slot->easing = easing;
    slot->active = true;
    *animation_id = slot->id;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_animation_tick(dak_animation_engine *engine,
                                       uint32_t delta_ms)
{
    if (engine == NULL || !engine->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_ANIMATIONS; ++i) {
        dak_animation *animation = &engine->animations[i];
        uint32_t progress;
        uint32_t eased;
        int64_t difference;
        int64_t value;
        if (!animation->active || animation->complete) continue;
        if (animation->duration_ms == 0u || animation->duration_ms > 3600000u ||
            animation->elapsed_ms > animation->duration_ms ||
            animation->easing < DAK_ANIMATION_LINEAR ||
            animation->easing > DAK_ANIMATION_EASE_IN_OUT) {
            return DAK_DESKTOP_INVALID_STATE;
        }
        if (delta_ms >= animation->duration_ms - animation->elapsed_ms) {
            animation->elapsed_ms = animation->duration_ms;
            animation->current_q16 = animation->to_q16;
            animation->complete = true;
            continue;
        }
        animation->elapsed_ms += delta_ms;
        progress = (uint32_t)(((uint64_t)animation->elapsed_ms * 65536u) /
                              animation->duration_ms);
        eased = animation_ease(progress, animation->easing);
        difference = (int64_t)animation->to_q16 - animation->from_q16;
        value = (int64_t)animation->from_q16 +
            (difference * (int64_t)eased) / INT64_C(65536);
        if (value < INT32_MIN || value > INT32_MAX) return DAK_DESKTOP_OVERFLOW;
        animation->current_q16 = (int32_t)value;
    }
    return DAK_DESKTOP_OK;
}

const dak_animation *dak_animation_find(const dak_animation_engine *engine,
                                         uint32_t animation_id)
{
    if (engine == NULL || !engine->initialized || animation_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_ANIMATIONS; ++i) {
        if (engine->animations[i].active && engine->animations[i].id == animation_id) {
            return &engine->animations[i];
        }
    }
    return NULL;
}

dak_desktop_status dak_notification_center_init(dak_notification_center *center)
{
    if (center == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)memset(center, 0, sizeof(*center));
    center->next_id = 1u;
    center->initialized = true;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_notification_post(dak_notification_center *center,
                                          uint64_t timestamp_ms,
                                          uint32_t severity,
                                          const char *title,
                                          const char *body,
                                          uint64_t *notification_id)
{
    dak_notification *slot;
    const size_t title_length = bounded_length(title, DAK_DESKTOP_LABEL_BYTES);
    const size_t body_length = bounded_length(body, DAK_DESKTOP_VALUE_BYTES);
    if (center == NULL || !center->initialized ||
        center->count > DAK_DESKTOP_MAX_NOTIFICATIONS || timestamp_ms == 0u ||
        severity > 3u || title == NULL || body == NULL ||
        title_length == 0u || title_length >= DAK_DESKTOP_LABEL_BYTES ||
        body_length >= DAK_DESKTOP_VALUE_BYTES || notification_id == NULL) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (center->next_id == 0u || center->next_id == UINT64_MAX) return DAK_DESKTOP_OVERFLOW;
    if (center->count == DAK_DESKTOP_MAX_NOTIFICATIONS) {
        memmove(&center->entries[0], &center->entries[1],
                (DAK_DESKTOP_MAX_NOTIFICATIONS - 1u) * sizeof(center->entries[0]));
        --center->count;
    }
    slot = &center->entries[center->count++];
    (void)memset(slot, 0, sizeof(*slot));
    slot->id = center->next_id++;
    slot->timestamp_ms = timestamp_ms;
    slot->severity = severity;
    memcpy(slot->title, title, title_length + 1u);
    memcpy(slot->body, body, body_length + 1u);
    slot->occupied = true;
    *notification_id = slot->id;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_notification_peek(const dak_notification_center *center,
                                          uint32_t newest_offset,
                                          const dak_notification **notification)
{
    if (center == NULL || notification == NULL || !center->initialized ||
        center->count > DAK_DESKTOP_MAX_NOTIFICATIONS) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (newest_offset >= center->count) return DAK_DESKTOP_QUEUE_EMPTY;
    *notification = &center->entries[center->count - 1u - newest_offset];
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_notification_dismiss(dak_notification_center *center,
                                             uint64_t notification_id)
{
    if (center == NULL || !center->initialized ||
        center->count > DAK_DESKTOP_MAX_NOTIFICATIONS || notification_id == 0u) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < center->count; ++i) {
        if (center->entries[i].id == notification_id) {
            if (i + 1u < center->count) {
                memmove(&center->entries[i], &center->entries[i + 1u],
                    (size_t)(center->count - i - 1u) * sizeof(center->entries[0]));
            }
            --center->count;
            (void)memset(&center->entries[center->count], 0, sizeof(center->entries[0]));
            return DAK_DESKTOP_OK;
        }
    }
    return DAK_DESKTOP_NOT_FOUND;
}

static dak_accessible_node *accessibility_node_mutable(dak_accessibility_tree *tree,
                                                        uint32_t node_id)
{
    if (tree == NULL || node_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_ACCESSIBLE_NODES; ++i) {
        if (tree->nodes[i].alive && tree->nodes[i].id == node_id) return &tree->nodes[i];
    }
    return NULL;
}

const dak_accessible_node *dak_accessibility_find(
    const dak_accessibility_tree *tree, uint32_t node_id)
{
    if (tree == NULL || !tree->initialized || node_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_ACCESSIBLE_NODES; ++i) {
        if (tree->nodes[i].alive && tree->nodes[i].id == node_id) return &tree->nodes[i];
    }
    return NULL;
}

dak_desktop_status dak_accessibility_init(dak_accessibility_tree *tree)
{
    if (tree == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)memset(tree, 0, sizeof(*tree));
    tree->next_id = 1u;
    tree->initialized = true;
    {
        uint32_t root_id = 0u;
        const dak_desktop_status status = dak_accessibility_add(
            tree, 0u, DAK_ACCESSIBLE_WINDOW, "Duck desktop", true, &root_id);
        if (status != DAK_DESKTOP_OK) return status;
        tree->root_id = root_id;
    }
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_accessibility_add(dak_accessibility_tree *tree,
                                          uint32_t parent_id,
                                          dak_accessible_role role,
                                          const char *label,
                                          bool enabled,
                                          uint32_t *node_id)
{
    dak_accessible_node *slot = NULL;
    dak_accessible_node *parent = NULL;
    const size_t label_length = bounded_length(label, DAK_DESKTOP_LABEL_BYTES);
    if (tree == NULL || !tree->initialized || node_id == NULL ||
        role < DAK_ACCESSIBLE_WINDOW || role > DAK_ACCESSIBLE_SLIDER ||
        label == NULL || label_length == 0u || label_length >= DAK_DESKTOP_LABEL_BYTES) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (parent_id != 0u) {
        parent = accessibility_node_mutable(tree, parent_id);
        if (parent == NULL) return DAK_DESKTOP_NOT_FOUND;
        if (parent->child_count == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    } else if (tree->root_id != 0u) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (tree->next_id == 0u || tree->next_id == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_ACCESSIBLE_NODES; ++i) {
        if (!tree->nodes[i].alive) { slot = &tree->nodes[i]; break; }
    }
    if (slot == NULL) return DAK_DESKTOP_CAPACITY;
    (void)memset(slot, 0, sizeof(*slot));
    slot->id = tree->next_id++;
    slot->parent_id = parent_id;
    slot->role = role;
    memcpy(slot->label, label, label_length + 1u);
    slot->enabled = enabled;
    slot->alive = true;
    if (parent != NULL) {
        if (parent->first_child_id == 0u) parent->first_child_id = slot->id;
        else {
            dak_accessible_node *last = accessibility_node_mutable(tree, parent->first_child_id);
            while (last != NULL && last->next_sibling_id != 0u) {
                last = accessibility_node_mutable(tree, last->next_sibling_id);
            }
            if (last == NULL) return DAK_DESKTOP_INVALID_STATE;
            last->next_sibling_id = slot->id;
        }
        ++parent->child_count;
    }
    *node_id = slot->id;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_accessibility_set_state(dak_accessibility_tree *tree,
                                                uint32_t node_id,
                                                bool enabled,
                                                bool selected)
{
    dak_accessible_node *node;
    if (tree == NULL || !tree->initialized || node_id == 0u) return DAK_DESKTOP_INVALID_ARGUMENT;
    node = accessibility_node_mutable(tree, node_id);
    if (node == NULL) return DAK_DESKTOP_NOT_FOUND;
    node->enabled = enabled;
    node->selected = selected;
    return DAK_DESKTOP_OK;
}

static void accessibility_remove_descendants(dak_accessibility_tree *tree,
                                               dak_accessible_node *node)
{
    uint32_t child_id = node->first_child_id;
    while (child_id != 0u) {
        dak_accessible_node *child = accessibility_node_mutable(tree, child_id);
        const uint32_t next_id = child != NULL ? child->next_sibling_id : 0u;
        if (child != NULL) {
            accessibility_remove_descendants(tree, child);
            (void)memset(child, 0, sizeof(*child));
        }
        child_id = next_id;
    }
}

dak_desktop_status dak_accessibility_remove(dak_accessibility_tree *tree,
                                             uint32_t node_id)
{
    dak_accessible_node *node;
    dak_accessible_node *parent;
    if (tree == NULL || !tree->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (node_id == tree->root_id) return DAK_DESKTOP_PERMISSION_DENIED;
    node = accessibility_node_mutable(tree, node_id);
    if (node == NULL) return DAK_DESKTOP_NOT_FOUND;
    parent = accessibility_node_mutable(tree, node->parent_id);
    if (parent != NULL) {
        uint32_t *link = &parent->first_child_id;
        while (*link != 0u && *link != node_id) {
            dak_accessible_node *sibling = accessibility_node_mutable(tree, *link);
            if (sibling == NULL) return DAK_DESKTOP_INVALID_STATE;
            link = &sibling->next_sibling_id;
        }
        if (*link == node_id) {
            *link = node->next_sibling_id;
            if (parent->child_count > 0u) --parent->child_count;
        }
    }
    accessibility_remove_descendants(tree, node);
    (void)memset(node, 0, sizeof(*node));
    return DAK_DESKTOP_OK;
}

static bool setting_key_valid(const char *key, size_t *length)
{
    const size_t size = bounded_length(key, DAK_DESKTOP_KEY_BYTES);
    if (key == NULL || size == 0u || size >= DAK_DESKTOP_KEY_BYTES) return false;
    for (size_t i = 0u; i < size; ++i) {
        const unsigned char ch = (unsigned char)key[i];
        const bool valid = (ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') ||
            ch == '_' || ch == '-' || ch == '.';
        if (!valid) return false;
    }
    *length = size;
    return true;
}

static bool setting_value_valid(dak_setting_type type, const char *value,
                                size_t *length)
{
    const size_t size = bounded_length(value, DAK_DESKTOP_VALUE_BYTES);
    if (value == NULL || size >= DAK_DESKTOP_VALUE_BYTES) return false;
    if (type == DAK_SETTING_STRING) {
        *length = size;
        return true;
    }
    if (type == DAK_SETTING_BOOLEAN) {
        if (strcmp(value, "true") != 0 && strcmp(value, "false") != 0) return false;
        *length = size;
        return true;
    }
    if (type == DAK_SETTING_INTEGER) {
        size_t i = (size > 0u && (value[0] == '-' || value[0] == '+')) ? 1u : 0u;
        if (i == size) return false;
        for (; i < size; ++i) if (value[i] < '0' || value[i] > '9') return false;
        *length = size;
        return true;
    }
    return false;
}

dak_desktop_status dak_settings_init(dak_settings_store *store)
{
    if (store == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)memset(store, 0, sizeof(*store));
    store->generation = 1u;
    store->initialized = true;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_settings_set(dak_settings_store *store,
                                     const char *key,
                                     dak_setting_type type,
                                     const char *value)
{
    size_t key_length;
    size_t value_length;
    dak_setting *slot = NULL;
    if (store == NULL || !store->initialized) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (!setting_key_valid(key, &key_length) ||
        !setting_value_valid(type, value, &value_length)) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (store->generation == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_SETTINGS; ++i) {
        if (store->entries[i].occupied && strcmp(store->entries[i].key, key) == 0) {
            slot = &store->entries[i];
            break;
        }
        if (slot == NULL && !store->entries[i].occupied) slot = &store->entries[i];
    }
    if (slot == NULL) return DAK_DESKTOP_CAPACITY;
    if (!slot->occupied) ++store->count;
    (void)memset(slot, 0, sizeof(*slot));
    memcpy(slot->key, key, key_length + 1u);
    memcpy(slot->value, value, value_length + 1u);
    slot->type = type;
    slot->occupied = true;
    ++store->generation;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_settings_get(const dak_settings_store *store,
                                     const char *key,
                                     const dak_setting **setting)
{
    size_t key_length;
    if (store == NULL || !store->initialized || setting == NULL ||
        !setting_key_valid(key, &key_length)) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)key_length;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_SETTINGS; ++i) {
        if (store->entries[i].occupied && strcmp(store->entries[i].key, key) == 0) {
            *setting = &store->entries[i];
            return DAK_DESKTOP_OK;
        }
    }
    *setting = NULL;
    return DAK_DESKTOP_NOT_FOUND;
}

dak_desktop_status dak_settings_remove(dak_settings_store *store,
                                        const char *key)
{
    size_t key_length;
    if (store == NULL || !store->initialized ||
        !setting_key_valid(key, &key_length)) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)key_length;
    if (store->generation == UINT32_MAX) return DAK_DESKTOP_OVERFLOW;
    for (size_t i = 0u; i < DAK_DESKTOP_MAX_SETTINGS; ++i) {
        if (store->entries[i].occupied && strcmp(store->entries[i].key, key) == 0) {
            (void)memset(&store->entries[i], 0, sizeof(store->entries[i]));
            --store->count;
            ++store->generation;
            return DAK_DESKTOP_OK;
        }
    }
    return DAK_DESKTOP_NOT_FOUND;
}

dak_desktop_status dak_app_event_bus_init(dak_app_event_bus *bus)
{
    if (bus == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    (void)memset(bus, 0, sizeof(*bus));
    bus->next_sequence = 1u;
    bus->initialized = true;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_app_event_send(dak_app_event_bus *bus,
                                       uint32_t caller_process,
                                       uint32_t destination_process,
                                       uint32_t event_type,
                                       int64_t value)
{
    uint32_t index;
    dak_app_event *event;
    if (bus == NULL || !bus->initialized ||
        bus->count > DAK_DESKTOP_MAX_EVENTS || caller_process == 0u ||
        destination_process == 0u || event_type == 0u) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (bus->count >= DAK_DESKTOP_MAX_EVENTS) return DAK_DESKTOP_QUEUE_FULL;
    if (bus->next_sequence == 0u || bus->next_sequence == UINT64_MAX) {
        return DAK_DESKTOP_OVERFLOW;
    }
    index = (bus->head + bus->count) % DAK_DESKTOP_MAX_EVENTS;
    event = &bus->events[index];
    event->sequence = bus->next_sequence++;
    event->source_process = caller_process;
    event->destination_process = destination_process;
    event->type = event_type;
    event->value = value;
    ++bus->count;
    return DAK_DESKTOP_OK;
}

dak_desktop_status dak_app_event_receive(dak_app_event_bus *bus,
                                          uint32_t caller_process,
                                          dak_app_event *event)
{
    if (bus == NULL || !bus->initialized ||
        bus->count > DAK_DESKTOP_MAX_EVENTS || caller_process == 0u || event == NULL) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < bus->count; ++i) {
        const uint32_t index = (bus->head + i) % DAK_DESKTOP_MAX_EVENTS;
        if (bus->events[index].destination_process == caller_process) {
            *event = bus->events[index];
            for (uint32_t j = i; j + 1u < bus->count; ++j) {
                const uint32_t current = (bus->head + j) % DAK_DESKTOP_MAX_EVENTS;
                const uint32_t next = (bus->head + j + 1u) % DAK_DESKTOP_MAX_EVENTS;
                bus->events[current] = bus->events[next];
            }
            {
                const uint32_t last = (bus->head + bus->count - 1u) %
                    DAK_DESKTOP_MAX_EVENTS;
                (void)memset(&bus->events[last], 0, sizeof(bus->events[last]));
            }
            --bus->count;
            return DAK_DESKTOP_OK;
        }
    }
    return DAK_DESKTOP_QUEUE_EMPTY;
}

dak_desktop_status dak_file_manager_normalize_path(const char *input,
                                                    char *output,
                                                    size_t output_capacity)
{
    size_t in_length;
    size_t out_length = 0u;
    size_t cursor = 0u;
    if (input == NULL || output == NULL || output_capacity < 2u) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    output[0] = '\0';
    in_length = bounded_length(input, 4096u);
    if (in_length == 0u || in_length >= 4096u) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (input[0] != '/' || input[0] == '\\') return DAK_DESKTOP_INVALID_ARGUMENT;
    output[out_length++] = '/';
    while (cursor < in_length) {
        size_t segment_start;
        size_t segment_length;
        while (cursor < in_length && input[cursor] == '/') ++cursor;
        if (cursor == in_length) break;
        segment_start = cursor;
        while (cursor < in_length && input[cursor] != '/') {
            const unsigned char ch = (unsigned char)input[cursor];
            if (ch < 0x20u || ch == 0x7fu || ch == '\\' || ch == ':') {
                return DAK_DESKTOP_INVALID_ARGUMENT;
            }
            ++cursor;
        }
        segment_length = cursor - segment_start;
        if (segment_length == 1u && input[segment_start] == '.') continue;
        if (segment_length == 2u && input[segment_start] == '.' &&
            input[segment_start + 1u] == '.') return DAK_DESKTOP_PERMISSION_DENIED;
        if (segment_length == 0u) continue;
        if (out_length > 1u) {
            if (out_length + 1u >= output_capacity) return DAK_DESKTOP_CAPACITY;
            output[out_length++] = '/';
        }
        if (segment_length >= output_capacity - out_length) return DAK_DESKTOP_CAPACITY;
        memcpy(output + out_length, input + segment_start, segment_length);
        out_length += segment_length;
    }
    if (out_length >= output_capacity) return DAK_DESKTOP_CAPACITY;
    output[out_length] = '\0';
    return DAK_DESKTOP_OK;
}

const char *dak_desktop_status_name(dak_desktop_status status)
{
    switch (status) {
        case DAK_DESKTOP_OK: return "ok";
        case DAK_DESKTOP_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_DESKTOP_INVALID_STATE: return "invalid-state";
        case DAK_DESKTOP_CAPACITY: return "capacity";
        case DAK_DESKTOP_NOT_FOUND: return "not-found";
        case DAK_DESKTOP_PERMISSION_DENIED: return "permission-denied";
        case DAK_DESKTOP_UNSUPPORTED: return "unsupported";
        case DAK_DESKTOP_OVERFLOW: return "overflow";
        case DAK_DESKTOP_QUEUE_FULL: return "queue-full";
        case DAK_DESKTOP_QUEUE_EMPTY: return "queue-empty";
        case DAK_DESKTOP_STALE_HANDLE: return "stale-handle";
        default: return "unknown";
    }
}
