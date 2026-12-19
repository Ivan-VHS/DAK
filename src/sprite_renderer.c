#include "dak/game/sprite_renderer.h"

#include <limits.h>
#include <string.h>

#define DAK_SPRITE_Q16_SHIFT 16U
#define DAK_SPRITE_DEFAULT_RATE DAK_SPRITE_RENDERER_Q16_ONE

static int address_range_valid(const void *address, uint64_t bytes) {
    const uintptr_t start = (uintptr_t)address;
    if (address == NULL || bytes == 0U) return 0;
    return bytes <= (uint64_t)(UINTPTR_MAX - start);
}

static int ranges_overlap(const void *left, uint64_t left_bytes,
                          const void *right, uint64_t right_bytes) {
    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;
    const uintptr_t left_end = left_start + (uintptr_t)left_bytes;
    const uintptr_t right_end = right_start + (uintptr_t)right_bytes;
    return left_start < right_end && right_start < left_end;
}

static int array_size_valid(uint32_t count, size_t item_size, size_t *bytes_out) {
    if (bytes_out == NULL || count == 0U || item_size == 0U) return 0;
    if ((size_t)count > SIZE_MAX / item_size) return 0;
    *bytes_out = (size_t)count * item_size;
    return 1;
}

static int page_valid(const DakSpriteAtlasPage *page) {
    uint64_t required;
    if (page == NULL || page->page_id == 0U || page->generation == 0U ||
        page->pixels == NULL || page->width == 0U || page->height == 0U ||
        page->width > DAK_SPRITE_RENDERER_MAX_TEXTURE_DIMENSION ||
        page->height > DAK_SPRITE_RENDERER_MAX_TEXTURE_DIMENSION ||
        page->pitch_bytes < page->width * 4U ||
        (page->pitch_bytes & 3U) != 0U ||
        ((uintptr_t)page->pixels & (uintptr_t)3U) != 0U) {
        return 0;
    }
    required = (uint64_t)page->pitch_bytes * (uint64_t)page->height;
    return required <= page->buffer_bytes &&
           page->buffer_bytes <= DAK_SPRITE_RENDERER_MAX_PAGE_BYTES &&
           address_range_valid(page->pixels, page->buffer_bytes);
}

static int target_valid(const DakSpriteTarget *target) {
    uint64_t required;
    if (target == NULL || target->pixels == NULL ||
        target->width == 0U || target->height == 0U ||
        target->width > DAK_SPRITE_RENDERER_MAX_TEXTURE_DIMENSION ||
        target->height > DAK_SPRITE_RENDERER_MAX_TEXTURE_DIMENSION ||
        target->pitch_bytes < target->width * 4U ||
        (target->pitch_bytes & 3U) != 0U ||
        ((uintptr_t)target->pixels & (uintptr_t)3U) != 0U) {
        return 0;
    }
    required = (uint64_t)target->pitch_bytes * (uint64_t)target->height;
    return required <= target->buffer_bytes &&
           address_range_valid(target->pixels, target->buffer_bytes);
}

static int frame_valid(const DakSpriteFrame *frame) {
    return frame != NULL && frame->page_id != 0U &&
           frame->page_generation != 0U &&
           frame->width > 0U && frame->height > 0U &&
           frame->width <= DAK_SPRITE_RENDERER_MAX_TEXTURE_DIMENSION &&
           frame->height <= DAK_SPRITE_RENDERER_MAX_TEXTURE_DIMENSION &&
           frame->duration_us > 0U;
}

static int clip_valid(const DakSpriteClip *clip,
                      const DakSpriteFrame *frames,
                      uint32_t frame_count) {
    uint64_t duration = 0U;
    uint32_t index;
    if (clip == NULL || clip->asset_id == 0U || clip->frame_count == 0U ||
        clip->frame_count > DAK_SPRITE_RENDERER_MAX_CLIP_FRAMES ||
        clip->first_frame > frame_count ||
        clip->frame_count > frame_count - clip->first_frame ||
        clip->duration_us == 0U || clip->reserved != 0U ||
        clip->playback_mode > (uint32_t)DAK_SPRITE_PLAY_PING_PONG) {
        return 0;
    }
    for (index = 0U; index < clip->frame_count; ++index) {
        const DakSpriteFrame *frame = &frames[clip->first_frame + index];
        if (!frame_valid(frame) || duration > UINT64_MAX - frame->duration_us) return 0;
        duration += frame->duration_us;
    }
    return duration == clip->duration_us;
}

static int renderer_valid(const DakSpriteRenderer *renderer) {
    return renderer != NULL &&
           renderer->struct_size == (uint32_t)sizeof(*renderer) &&
           renderer->initialized == 1U &&
           renderer->pages != NULL && renderer->page_capacity > 0U &&
           renderer->frames != NULL && renderer->frame_count > 0U &&
           renderer->clips != NULL && renderer->clip_count > 0U &&
           renderer->sort_order != NULL && renderer->sort_scratch != NULL &&
           renderer->sort_capacity > 0U;
}

static DakSpriteAtlasPage *find_page(DakSpriteRenderer *renderer, uint64_t page_id) {
    uint32_t index;
    for (index = 0U; index < renderer->page_capacity; ++index) {
        DakSpriteAtlasPage *page = &renderer->pages[index];
        if (page->active == 1U && page->page_id == page_id) return page;
    }
    return NULL;
}

static const DakSpriteClip *find_clip(const DakSpriteRenderer *renderer,
                                      uint64_t asset_id) {
    uint32_t low = 0U;
    uint32_t high = renderer->clip_count;
    while (low < high) {
        const uint32_t middle = low + (high - low) / 2U;
        const uint64_t candidate = renderer->clips[middle].asset_id;
        if (candidate < asset_id) low = middle + 1U;
        else high = middle;
    }
    if (low < renderer->clip_count &&
        renderer->clips[low].asset_id == asset_id) {
        return &renderer->clips[low];
    }
    return NULL;
}

static uint64_t add_mod(uint64_t left, uint64_t right, uint64_t modulus) {
    if (left >= modulus - right) return left - (modulus - right);
    return left + right;
}

static uint64_t multiply_mod(uint64_t left, uint64_t right, uint64_t modulus) {
    uint64_t result = 0U;
    if (modulus == 1U) return 0U;
    left %= modulus;
    while (right != 0U) {
        if ((right & UINT64_C(1)) != 0U) result = add_mod(result, left, modulus);
        right >>= 1U;
        if (right != 0U) left = add_mod(left, left, modulus);
    }
    return result;
}

static uint64_t scaled_time_mod(uint64_t elapsed_us, uint32_t rate_q16,
                                uint64_t modulus) {
    const uint64_t whole = elapsed_us / UINT64_C(65536);
    const uint64_t fraction = elapsed_us % UINT64_C(65536);
    const uint64_t whole_part =
        multiply_mod(whole, (uint64_t)rate_q16, modulus);
    const uint64_t fraction_part =
        ((fraction * (uint64_t)rate_q16) / UINT64_C(65536)) % modulus;
    return add_mod(whole_part, fraction_part, modulus);
}

static uint64_t scaled_time_saturating(uint64_t elapsed_us, uint32_t rate_q16) {
    const uint64_t whole = elapsed_us / UINT64_C(65536);
    const uint64_t fraction = elapsed_us % UINT64_C(65536);
    const uint64_t fraction_part =
        (fraction * (uint64_t)rate_q16) / UINT64_C(65536);
    if (whole > (UINT64_MAX - fraction_part) / (uint64_t)rate_q16) {
        return UINT64_MAX;
    }
    return whole * (uint64_t)rate_q16 + fraction_part;
}

static uint32_t resolve_frame_index(const DakSpriteRenderer *renderer,
                                    const DakSpriteClip *clip,
                                    const DakSpriteInstance *instance,
                                    uint64_t now_us) {
    const uint64_t elapsed = now_us >= instance->start_time_us
        ? now_us - instance->start_time_us : 0U;
    const uint32_t rate = instance->playback_rate_q16 == 0U
        ? DAK_SPRITE_DEFAULT_RATE : instance->playback_rate_q16;
    uint64_t position;
    uint64_t cursor = 0U;
    uint32_t index;

    if (clip->playback_mode == (uint32_t)DAK_SPRITE_PLAY_LOOP) {
        position = scaled_time_mod(elapsed, rate, clip->duration_us);
    } else if (clip->playback_mode == (uint32_t)DAK_SPRITE_PLAY_PING_PONG) {
        const uint64_t period = clip->duration_us * UINT64_C(2);
        const uint64_t phase = scaled_time_mod(elapsed, rate, period);
        position = phase < clip->duration_us
            ? phase : period - phase - UINT64_C(1);
    } else {
        position = scaled_time_saturating(elapsed, rate);
        if (position >= clip->duration_us) position = clip->duration_us - UINT64_C(1);
    }

    for (index = 0U; index < clip->frame_count; ++index) {
        const uint32_t frame_index = clip->first_frame + index;
        const uint64_t next = cursor +
            (uint64_t)renderer->frames[frame_index].duration_us;
        if (position < next) return frame_index;
        cursor = next;
    }
    return clip->first_frame + clip->frame_count - 1U;
}

static uint64_t sort_key(const DakSpriteInstance *instance) {
    const uint32_t layer = (uint32_t)instance->layer ^ UINT32_C(0x80000000);
    const uint32_t y = (uint32_t)instance->y_q16 ^ UINT32_C(0x80000000);
    return ((uint64_t)layer << 32U) | (uint64_t)y;
}

static void stable_radix_sort(DakSpriteRenderer *renderer,
                              const DakSpriteInstance *instances,
                              uint32_t count) {
    uint32_t index;
    uint32_t pass;
    for (index = 0U; index < count; ++index) renderer->sort_order[index] = index;

    for (pass = 0U; pass < 8U; ++pass) {
        uint32_t buckets[256] = {0U};
        uint32_t offsets[256];
        uint32_t *source = (pass & 1U) == 0U
            ? renderer->sort_order : renderer->sort_scratch;
        uint32_t *destination = (pass & 1U) == 0U
            ? renderer->sort_scratch : renderer->sort_order;
        uint32_t position = 0U;
        const uint32_t shift = pass * 8U;

        for (index = 0U; index < count; ++index) {
            const uint64_t key = sort_key(&instances[source[index]]);
            const uint32_t bucket = (uint32_t)((key >> shift) & UINT64_C(0xff));
            ++buckets[bucket];
        }
        for (index = 0U; index < 256U; ++index) {
            offsets[index] = position;
            position += buckets[index];
        }
        for (index = 0U; index < count; ++index) {
            const uint32_t item = source[index];
            const uint64_t key = sort_key(&instances[item]);
            const uint32_t bucket = (uint32_t)((key >> shift) & UINT64_C(0xff));
            destination[offsets[bucket]] = item;
            ++offsets[bucket];
        }
    }
}

static int64_t q16_round_to_pixel(int64_t value_q16) {
    if (value_q16 >= 0) {
        return (value_q16 + INT64_C(32768)) / INT64_C(65536);
    }
    return -(((-value_q16) + INT64_C(32768)) / INT64_C(65536));
}

static uint8_t multiply_channel(uint8_t left, uint8_t right) {
    return (uint8_t)(((uint32_t)left * (uint32_t)right + UINT32_C(127)) /
                     UINT32_C(255));
}

static uint8_t add_clamped(uint8_t left, uint8_t right) {
    const uint32_t sum = (uint32_t)left + (uint32_t)right;
    return (uint8_t)(sum > UINT32_C(255) ? UINT32_C(255) : sum);
}

static uint32_t tint_premultiplied(uint32_t source, uint32_t tint) {
    const uint8_t source_alpha = (uint8_t)(source >> 24U);
    const uint8_t tint_alpha = (uint8_t)(tint >> 24U);
    const uint8_t alpha = multiply_channel(source_alpha, tint_alpha);
    const uint8_t red = multiply_channel(
        multiply_channel((uint8_t)(source >> 16U), (uint8_t)(tint >> 16U)),
        tint_alpha);
    const uint8_t green = multiply_channel(
        multiply_channel((uint8_t)(source >> 8U), (uint8_t)(tint >> 8U)),
        tint_alpha);
    const uint8_t blue = multiply_channel(
        multiply_channel((uint8_t)source, (uint8_t)tint), tint_alpha);
    return ((uint32_t)alpha << 24U) | ((uint32_t)red << 16U) |
           ((uint32_t)green << 8U) | (uint32_t)blue;
}

static uint32_t blend_premultiplied(uint32_t source, uint32_t destination) {
    const uint8_t alpha = (uint8_t)(source >> 24U);
    const uint8_t inverse = (uint8_t)(UINT32_C(255) - (uint32_t)alpha);
    const uint8_t out_alpha = add_clamped(
        alpha, multiply_channel((uint8_t)(destination >> 24U), inverse));
    const uint8_t out_red = add_clamped(
        (uint8_t)(source >> 16U),
        multiply_channel((uint8_t)(destination >> 16U), inverse));
    const uint8_t out_green = add_clamped(
        (uint8_t)(source >> 8U),
        multiply_channel((uint8_t)(destination >> 8U), inverse));
    const uint8_t out_blue = add_clamped(
        (uint8_t)source, multiply_channel((uint8_t)destination, inverse));
    return ((uint32_t)out_alpha << 24U) | ((uint32_t)out_red << 16U) |
           ((uint32_t)out_green << 8U) | (uint32_t)out_blue;
}

static int draw_frame(const DakSpriteTarget *target,
                      const DakSpriteAtlasPage *page,
                      const DakSpriteFrame *frame,
                      const DakSpriteInstance *instance,
                      uint64_t *covered_pixels_out) {
    const uint64_t scaled_width =
        (uint64_t)frame->width * (uint64_t)(uint32_t)instance->scale_x_q16;
    const uint64_t scaled_height =
        (uint64_t)frame->height * (uint64_t)(uint32_t)instance->scale_y_q16;
    const uint64_t dest_width = (scaled_width + UINT64_C(32768)) >> 16U;
    const uint64_t dest_height = (scaled_height + UINT64_C(32768)) >> 16U;
    const int64_t pivot_x = ((int64_t)frame->pivot_x_q16 *
                             (int64_t)instance->scale_x_q16) / INT64_C(65536);
    const int64_t pivot_y = ((int64_t)frame->pivot_y_q16 *
                             (int64_t)instance->scale_y_q16) / INT64_C(65536);
    const int64_t left = q16_round_to_pixel((int64_t)instance->x_q16 - pivot_x);
    const int64_t top = q16_round_to_pixel((int64_t)instance->y_q16 - pivot_y);
    const int64_t right = left + (int64_t)dest_width;
    const int64_t bottom = top + (int64_t)dest_height;
    const int64_t clip_left = left > 0 ? left : 0;
    const int64_t clip_top = top > 0 ? top : 0;
    const int64_t clip_right =
        right < (int64_t)target->width ? right : (int64_t)target->width;
    const int64_t clip_bottom =
        bottom < (int64_t)target->height ? bottom : (int64_t)target->height;
    int64_t dy;

    if (dest_width == 0U || dest_height == 0U ||
        frame->x > page->width || frame->y > page->height ||
        frame->width > page->width - frame->x ||
        frame->height > page->height - frame->y ||
        ranges_overlap(page->pixels, page->buffer_bytes,
                       target->pixels, target->buffer_bytes) ||
        clip_left >= clip_right || clip_top >= clip_bottom) {
        return 0;
    }

    for (dy = clip_top; dy < clip_bottom; ++dy) {
        const uint64_t relative_y = (uint64_t)(dy - top);
        const uint32_t source_y = frame->y + (uint32_t)(
            (relative_y * (uint64_t)frame->height) / dest_height);
        const uint8_t *source_bytes = (const uint8_t *)page->pixels +
            (uint64_t)source_y * (uint64_t)page->pitch_bytes;
        const uint32_t *source_row = (const uint32_t *)source_bytes;
        uint8_t *target_bytes = (uint8_t *)target->pixels +
            (uint64_t)dy * (uint64_t)target->pitch_bytes;
        uint32_t *target_row = (uint32_t *)target_bytes;
        int64_t dx;

        for (dx = clip_left; dx < clip_right; ++dx) {
            const uint64_t relative_x = (uint64_t)(dx - left);
            const uint32_t source_x = frame->x + (uint32_t)(
                (relative_x * (uint64_t)frame->width) / dest_width);
            const uint32_t source_pixel = source_row[source_x];
            const uint32_t tinted = tint_premultiplied(source_pixel,
                                                        instance->tint_argb);
            if ((tinted >> 24U) != 0U) {
                const uint32_t target_x = (uint32_t)dx;
                target_row[target_x] =
                    blend_premultiplied(tinted, target_row[target_x]);
                ++(*covered_pixels_out);
            }
        }
    }
    return 1;
}

const char *dak_sprite_status_name(DakSpriteStatus status) {
    switch (status) {
        case DAK_SPRITE_OK: return "ok";
        case DAK_SPRITE_INVALID_ARGUMENT: return "invalid argument";
        case DAK_SPRITE_ABI_MISMATCH: return "ABI mismatch";
        case DAK_SPRITE_NOT_INITIALIZED: return "renderer not initialized";
        case DAK_SPRITE_CAPACITY: return "capacity limit reached";
        case DAK_SPRITE_DUPLICATE_PAGE: return "duplicate atlas page";
        case DAK_SPRITE_PAGE_NOT_FOUND: return "atlas page not found";
        case DAK_SPRITE_STALE_PAGE: return "stale atlas page generation";
        case DAK_SPRITE_INVALID_ATLAS: return "invalid atlas page";
        case DAK_SPRITE_INVALID_CLIP: return "invalid animation clip";
        case DAK_SPRITE_BUFFER_TOO_SMALL: return "sort buffer is too small";
        default: return "unknown sprite status";
    }
}

DakSpriteStatus dak_sprite_renderer_init(
    DakSpriteRenderer *renderer,
    const DakSpriteRendererConfig *config) {
    size_t page_bytes;
    size_t order_bytes;
    size_t scratch_bytes;
    uint32_t index;

    if (renderer == NULL || config == NULL) return DAK_SPRITE_INVALID_ARGUMENT;
    if (config->struct_size != (uint32_t)sizeof(*config) ||
        config->abi_major != DAK_SPRITE_RENDERER_ABI_MAJOR ||
        config->abi_minor > DAK_SPRITE_RENDERER_ABI_MINOR) {
        return DAK_SPRITE_ABI_MISMATCH;
    }
    if (config->pages == NULL || config->frames == NULL || config->clips == NULL ||
        config->sort_order == NULL || config->sort_scratch == NULL) {
        return DAK_SPRITE_INVALID_ARGUMENT;
    }
    if (config->page_capacity == 0U ||
        config->page_capacity > DAK_SPRITE_RENDERER_MAX_PAGES ||
        config->frame_count == 0U || config->clip_count == 0U ||
        config->sort_capacity == 0U ||
        config->sort_capacity > DAK_SPRITE_RENDERER_MAX_INSTANCES) {
        return DAK_SPRITE_CAPACITY;
    }
    if (!array_size_valid(config->page_capacity, sizeof(*config->pages), &page_bytes) ||
        !array_size_valid(config->sort_capacity, sizeof(*config->sort_order), &order_bytes) ||
        !array_size_valid(config->sort_capacity, sizeof(*config->sort_scratch), &scratch_bytes) ||
        !address_range_valid(config->pages, (uint64_t)page_bytes) ||
        !address_range_valid(config->frames,
            (uint64_t)config->frame_count * (uint64_t)sizeof(*config->frames)) ||
        !address_range_valid(config->clips,
            (uint64_t)config->clip_count * (uint64_t)sizeof(*config->clips)) ||
        !address_range_valid(config->sort_order, (uint64_t)order_bytes) ||
        !address_range_valid(config->sort_scratch, (uint64_t)scratch_bytes)) {
        return DAK_SPRITE_INVALID_ARGUMENT;
    }
    if (ranges_overlap(config->sort_order, (uint64_t)order_bytes,
                       config->sort_scratch, (uint64_t)scratch_bytes) ||
        ranges_overlap(config->pages, (uint64_t)page_bytes,
                       config->sort_order, (uint64_t)order_bytes) ||
        ranges_overlap(config->pages, (uint64_t)page_bytes,
                       config->sort_scratch, (uint64_t)scratch_bytes) ||
        ranges_overlap(renderer, (uint64_t)sizeof(*renderer),
                       config->pages, (uint64_t)page_bytes)) {
        return DAK_SPRITE_INVALID_ARGUMENT;
    }

    for (index = 0U; index < config->frame_count; ++index) {
        if (!frame_valid(&config->frames[index])) return DAK_SPRITE_INVALID_ATLAS;
    }
    for (index = 0U; index < config->clip_count; ++index) {
        if (!clip_valid(&config->clips[index], config->frames, config->frame_count)) {
            return DAK_SPRITE_INVALID_CLIP;
        }
        if (index > 0U &&
            config->clips[index - 1U].asset_id >= config->clips[index].asset_id) {
            return DAK_SPRITE_INVALID_CLIP;
        }
    }

    memset(config->pages, 0, page_bytes);
    memset(renderer, 0, sizeof(*renderer));
    renderer->struct_size = (uint32_t)sizeof(*renderer);
    renderer->initialized = 1U;
    renderer->pages = config->pages;
    renderer->page_capacity = config->page_capacity;
    renderer->frames = config->frames;
    renderer->frame_count = config->frame_count;
    renderer->clips = config->clips;
    renderer->clip_count = config->clip_count;
    renderer->sort_order = config->sort_order;
    renderer->sort_scratch = config->sort_scratch;
    renderer->sort_capacity = config->sort_capacity;
    return DAK_SPRITE_OK;
}

DakSpriteStatus dak_sprite_renderer_shutdown(DakSpriteRenderer *renderer) {
    if (!renderer_valid(renderer)) return DAK_SPRITE_NOT_INITIALIZED;
    memset(renderer->pages, 0,
           (size_t)renderer->page_capacity * sizeof(*renderer->pages));
    memset(renderer, 0, sizeof(*renderer));
    return DAK_SPRITE_OK;
}

DakSpriteStatus dak_sprite_atlas_page_register(
    DakSpriteRenderer *renderer,
    const DakSpriteAtlasPage *page) {
    uint32_t index;
    uint32_t free_index = UINT32_MAX;
    if (!renderer_valid(renderer)) return DAK_SPRITE_NOT_INITIALIZED;
    if (!page_valid(page)) return DAK_SPRITE_INVALID_ATLAS;

    for (index = 0U; index < renderer->page_capacity; ++index) {
        DakSpriteAtlasPage *current = &renderer->pages[index];
        if (current->active == 1U && current->page_id == page->page_id) {
            if (page->generation <= current->generation) return DAK_SPRITE_STALE_PAGE;
            *current = *page;
            current->active = 1U;
            return DAK_SPRITE_OK;
        }
        if (free_index == UINT32_MAX && current->active == 0U) free_index = index;
    }
    if (free_index == UINT32_MAX) return DAK_SPRITE_CAPACITY;
    renderer->pages[free_index] = *page;
    renderer->pages[free_index].active = 1U;
    return DAK_SPRITE_OK;
}

DakSpriteStatus dak_sprite_atlas_page_unload(
    DakSpriteRenderer *renderer,
    uint64_t page_id,
    uint32_t generation) {
    DakSpriteAtlasPage *page;
    if (!renderer_valid(renderer)) return DAK_SPRITE_NOT_INITIALIZED;
    if (page_id == 0U || generation == 0U) return DAK_SPRITE_INVALID_ARGUMENT;
    page = find_page(renderer, page_id);
    if (page == NULL) return DAK_SPRITE_PAGE_NOT_FOUND;
    if (page->generation != generation) return DAK_SPRITE_STALE_PAGE;
    memset(page, 0, sizeof(*page));
    return DAK_SPRITE_OK;
}

DakSpriteStatus dak_sprite_renderer_render(
    DakSpriteRenderer *renderer,
    const DakSpriteTarget *target,
    const DakSpriteInstance *instances,
    uint32_t instance_count,
    uint64_t now_us,
    DakSpriteRenderStats *stats_out) {
    DakSpriteRenderStats stats;
    uint32_t index;
    uint64_t previous_page = 0U;

    if (!renderer_valid(renderer)) return DAK_SPRITE_NOT_INITIALIZED;
    if (!target_valid(target) || stats_out == NULL ||
        (instance_count > 0U && instances == NULL)) {
        return DAK_SPRITE_INVALID_ARGUMENT;
    }
    if (instance_count > renderer->sort_capacity ||
        instance_count > DAK_SPRITE_RENDERER_MAX_INSTANCES) {
        return DAK_SPRITE_BUFFER_TOO_SMALL;
    }
    if (instance_count > 0U &&
        !address_range_valid(instances,
            (uint64_t)instance_count * (uint64_t)sizeof(*instances))) {
        return DAK_SPRITE_INVALID_ARGUMENT;
    }

    for (index = 0U; index < instance_count; ++index) {
        const DakSpriteInstance *instance = &instances[index];
        const uint32_t rate = instance->playback_rate_q16 == 0U
            ? DAK_SPRITE_DEFAULT_RATE : instance->playback_rate_q16;
        if (instance->asset_id == 0U || instance->scale_x_q16 <= 0 ||
            instance->scale_y_q16 <= 0 ||
            instance->scale_x_q16 > DAK_SPRITE_RENDERER_MAX_SCALE_Q16 ||
            instance->scale_y_q16 > DAK_SPRITE_RENDERER_MAX_SCALE_Q16 ||
            rate == 0U || rate > (uint32_t)DAK_SPRITE_RENDERER_MAX_SCALE_Q16 ||
            instance->flags != 0U) {
            return DAK_SPRITE_INVALID_ARGUMENT;
        }
    }

    memset(&stats, 0, sizeof(stats));
    stats.struct_size = (uint32_t)sizeof(stats);
    stats.submitted_instances = instance_count;
    stable_radix_sort(renderer, instances, instance_count);

    for (index = 0U; index < instance_count; ++index) {
        const uint32_t instance_index = renderer->sort_order[index];
        const DakSpriteInstance *instance = &instances[instance_index];
        const DakSpriteClip *clip = find_clip(renderer, instance->asset_id);
        const DakSpriteFrame *frame;
        DakSpriteAtlasPage *page;
        uint32_t frame_index;

        if (clip == NULL) {
            ++stats.skipped_instances;
            continue;
        }
        frame_index = resolve_frame_index(renderer, clip, instance, now_us);
        frame = &renderer->frames[frame_index];
        page = find_page(renderer, frame->page_id);
        if (page == NULL || page->generation != frame->page_generation ||
            !page_valid(page)) {
            ++stats.skipped_instances;
            continue;
        }
        if (draw_frame(target, page, frame, instance, &stats.covered_pixels) == 0) {
            ++stats.skipped_instances;
            continue;
        }
        ++stats.drawn_instances;
        if (previous_page != page->page_id) {
            ++stats.atlas_page_switches;
            previous_page = page->page_id;
        }
    }

    *stats_out = stats;
    return DAK_SPRITE_OK;
}
