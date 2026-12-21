#include "innovation_core.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static bool bounded_length(const char *text, size_t capacity, size_t *length)
{
    if (text == NULL || length == NULL || capacity == 0u) return false;
    for (size_t i = 0u; i < capacity; ++i) {
        if (text[i] == '\0') { *length = i; return true; }
    }
    return false;
}

static bool identifier_ok(const char *text, size_t capacity)
{
    size_t length = 0u;
    if (!bounded_length(text, capacity, &length) || length == 0u) return false;
    for (size_t i = 0u; i < length; ++i) {
        const char c = text[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
            || (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
    }
    return true;
}

static bool hex_digit(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

mora_innovation_result mora_plan_window_tiles(uint32_t width, uint32_t height,
    uint32_t count, uint32_t gutter, mora_tile_plan *plan)
{
    if (plan == NULL || width < 320u || height < 240u || width > 16384u || height > 16384u
        || count == 0u || count > MORA_INNOVATION_MAX_WINDOWS || gutter > 64u)
        return MORA_INNOVATION_INVALID_ARGUMENT;

    uint32_t columns = 1u;
    while (columns * columns < count) ++columns;
    if (count == 2u) columns = 2u;
    const uint32_t rows = (count + columns - 1u) / columns;
    const uint64_t h_gutters = (uint64_t)gutter * (uint64_t)(columns + 1u);
    const uint64_t v_gutters = (uint64_t)gutter * (uint64_t)(rows + 1u);
    if (h_gutters >= width || v_gutters >= height) return MORA_INNOVATION_LIMIT_EXCEEDED;
    const uint32_t cell_w = (width - (uint32_t)h_gutters) / columns;
    const uint32_t cell_h = (height - (uint32_t)v_gutters) / rows;
    if (cell_w < 160u || cell_h < 120u) return MORA_INNOVATION_LIMIT_EXCEEDED;

    mora_tile_plan result = {0};
    result.count = count;
    for (uint32_t i = 0u; i < count; ++i) {
        const uint32_t col = i % columns;
        const uint32_t row = i / columns;
        const uint64_t x = (uint64_t)gutter + (uint64_t)col * (uint64_t)(cell_w + gutter);
        const uint64_t y = (uint64_t)gutter + (uint64_t)row * (uint64_t)(cell_h + gutter);
        if (x > (uint64_t)INT32_MAX || y > (uint64_t)INT32_MAX) return MORA_INNOVATION_LIMIT_EXCEEDED;
        result.windows[i] = (mora_rect_i32){(int32_t)x, (int32_t)y, (int32_t)cell_w, (int32_t)cell_h};
    }
    *plan = result;
    return MORA_INNOVATION_OK;
}

uint32_t mora_attention_density(uint32_t windows, uint32_t operations, uint32_t notices)
{
    const uint64_t score = (uint64_t)windows * 8u + (uint64_t)operations * 14u
        + (uint64_t)notices * 2u;
    return score >= 100u ? 100u : (uint32_t)score;
}

mora_innovation_result mora_chrono_validate(const mora_chrono_descriptor *item, uint64_t maximum)
{
    if (item == NULL || item->id == 0u || item->timestamp_ms == 0u || maximum == 0u)
        return MORA_INNOVATION_INVALID_ARGUMENT;
    if (item->size_bytes > maximum || item->size_bytes > MORA_INNOVATION_MAX_CHRONO_FILE_BYTES)
        return MORA_INNOVATION_LIMIT_EXCEEDED;

    size_t name_len = 0u, digest_len = 0u;
    if (!bounded_length(item->display_name, sizeof(item->display_name), &name_len) || name_len == 0u
        || !bounded_length(item->sha256_hex, sizeof(item->sha256_hex), &digest_len) || digest_len != 64u)
        return MORA_INNOVATION_INVALID_ARGUMENT;
    for (size_t i = 0u; i < name_len; ++i) {
        const unsigned char c = (unsigned char)item->display_name[i];
        if (c < 32u || c == 127u || c == '/' || c == '\\') return MORA_INNOVATION_INVALID_ARGUMENT;
    }
    for (size_t i = 0u; i < digest_len; ++i)
        if (!hex_digit(item->sha256_hex[i])) return MORA_INNOVATION_INVALID_ARGUMENT;
    return MORA_INNOVATION_OK;
}

mora_innovation_result mora_sandbox_validate(const mora_sandbox_request *request)
{
    if (request == NULL) return MORA_INNOVATION_INVALID_ARGUMENT;
    if (request->cpu_quota_percent < 1u || request->cpu_quota_percent > 400u
        || request->memory_mib < 64u || request->memory_mib > 16384u
        || request->storage_mib < 64u || request->storage_mib > 65536u
        || request->process_limit < 1u || request->process_limit > 16u)
        return MORA_INNOVATION_LIMIT_EXCEEDED;
    return MORA_INNOVATION_OK;
}

mora_innovation_result mora_kinetic_step(int64_t *position, int64_t *velocity,
    uint32_t elapsed_ms, uint16_t friction)
{
    if (position == NULL || velocity == NULL || elapsed_ms == 0u || elapsed_ms > 100u
        || friction > 9000u || *position < -INT64_C(1000000000) || *position > INT64_C(1000000000)
        || *velocity < -INT64_C(1000000000) || *velocity > INT64_C(1000000000))
        return MORA_INNOVATION_INVALID_ARGUMENT;
    const int64_t delta = (*velocity * (int64_t)elapsed_ms) / INT64_C(1000);
    const int64_t next_position = *position + delta;
    if (next_position < -INT64_C(1000000000) || next_position > INT64_C(1000000000))
        return MORA_INNOVATION_LIMIT_EXCEEDED;
    const uint32_t damping = ((uint32_t)friction * elapsed_ms) / 1000u;
    const int64_t next_velocity = (*velocity * (int64_t)(10000u - damping)) / INT64_C(10000);
    *position = next_position;
    *velocity = next_velocity;
    return MORA_INNOVATION_OK;
}

mora_innovation_result mora_spatial_scene_validate(const mora_spatial_zone *zones, uint32_t count)
{
    if (zones == NULL || count == 0u || count > MORA_INNOVATION_MAX_SPATIAL_ZONES)
        return MORA_INNOVATION_INVALID_ARGUMENT;
    for (uint32_t i = 0u; i < count; ++i) {
        if (zones[i].id == 0u || zones[i].x_milli < -1000 || zones[i].x_milli > 1000
            || zones[i].y_milli < -1000 || zones[i].y_milli > 1000
            || zones[i].z_milli < -1000 || zones[i].z_milli > 1000)
            return MORA_INNOVATION_INVALID_ARGUMENT;
        for (uint32_t j = 0u; j < i; ++j)
            if (zones[i].id == zones[j].id) return MORA_INNOVATION_INVALID_ARGUMENT;
    }
    return MORA_INNOVATION_OK;
}

mora_innovation_result mora_peer_offer_admit(const mora_peer_offer *offer, uint64_t now,
    uint64_t allowed, bool trusted)
{
    if (offer == NULL || now == 0u || offer->version != 1u
        || !identifier_ok(offer->peer_id, sizeof(offer->peer_id)) || offer->expires_at_ms == 0u)
        return MORA_INNOVATION_INVALID_ARGUMENT;
    if (offer->expires_at_ms <= now) return MORA_INNOVATION_EXPIRED;
    if (!trusted || (offer->requested_capabilities & ~allowed) != 0u)
        return MORA_INNOVATION_POLICY_DENIED;
    return MORA_INNOVATION_OK;
}

mora_innovation_result mora_context_validate(const mora_context_item *items, uint32_t count)
{
    if (items == NULL || count == 0u || count > MORA_INNOVATION_MAX_CONTEXT_ITEMS)
        return MORA_INNOVATION_INVALID_ARGUMENT;
    uint64_t total = 0u;
    for (uint32_t i = 0u; i < count; ++i) {
        size_t title_len = 0u;
        if (!identifier_ok(items[i].app_id, sizeof(items[i].app_id))
            || !bounded_length(items[i].title, sizeof(items[i].title), &title_len) || title_len == 0u)
            return MORA_INNOVATION_INVALID_ARGUMENT;
        for (size_t j = 0u; j < title_len; ++j) {
            const unsigned char c = (unsigned char)items[i].title[j];
            if (c < 32u || c == 127u) return MORA_INNOVATION_INVALID_ARGUMENT;
        }
        total += items[i].metadata_bytes;
        if (total > MORA_INNOVATION_MAX_CONTEXT_BYTES) return MORA_INNOVATION_LIMIT_EXCEEDED;
    }
    return MORA_INNOVATION_OK;
}

mora_innovation_result mora_sleep_transition_validate(mora_sleep_profile current,
    mora_sleep_profile next, bool user_initiated)
{
    if (current < MORA_SLEEP_AWAKE || current > MORA_SLEEP_DEEP_FOCUS
        || next < MORA_SLEEP_AWAKE || next > MORA_SLEEP_DEEP_FOCUS)
        return MORA_INNOVATION_INVALID_ARGUMENT;
    return user_initiated ? MORA_INNOVATION_OK : MORA_INNOVATION_POLICY_DENIED;
}

mora_innovation_result mora_chameleon_profile_validate(mora_chameleon_profile profile)
{
    return profile >= MORA_CHAMELEON_STUDIO && profile <= MORA_CHAMELEON_PRESENTATION
        ? MORA_INNOVATION_OK : MORA_INNOVATION_INVALID_ARGUMENT;
}
