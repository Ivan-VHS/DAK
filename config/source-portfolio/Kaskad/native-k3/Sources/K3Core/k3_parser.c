#include "k3_parser.h"
#include <stdio.h>
#include <string.h>

static int digit(unsigned char c) { return c >= (unsigned char)'0' && c <= (unsigned char)'9'; }

int k3_parse_n(const char *text, size_t length, int mode, K3Value *out)
{
    size_t start = 0u, i;
    K3Value parsed;

    if (!text || !out || (mode != 0 && mode != 1) ||
        length == 0u || length >= K3_MAX_TEXT) {
        return -1;
    }
    for (i = 0u; i < length; ++i) {
        const unsigned char value = (unsigned char)text[i];
        if (value == 0u || value > 0x7fu) return -1;
    }

    memset(&parsed, 0, sizeof(parsed));
    parsed.padded_import = (uint8_t)mode;
    if (length == 1u && text[0] == '0') {
        parsed.is_zero = 1u;
        *out = parsed;
        return 0;
    }
    if (text[0] < '1' || text[0] > '9') return -1;

    for (i = 0u; i <= length; ++i) {
        if (i == length || text[i] == 'k') {
            size_t width = i - start;
            uint32_t value = 0u;
            if (width == 0u || width > 3u || parsed.count >= K3_MAX_GROUPS) return -1;
            if (mode == 0 && width > 1u && text[start] == '0') return -1;
            for (size_t j = start; j < i; ++j) {
                if (!digit((unsigned char)text[j])) return -1;
                value = value * 10u + (uint32_t)(text[j] - '0');
            }
            if (value > 999u || (parsed.count == 0u && value == 0u)) return -1;
            parsed.groups[parsed.count] = (uint16_t)value;
            parsed.widths[parsed.count] = (uint8_t)width;
            ++parsed.count;
            if (i == length) break;
            start = i + 1u;
            if (start == length) {
                parsed.implicit_trailing_zero = 1u;
                break;
            }
            if (text[start] == 'k') return -1;
        } else if (!digit((unsigned char)text[i])) {
            return -1;
        }
    }

    if (!parsed.count) return -1;
    if (mode == 0 && !parsed.implicit_trailing_zero &&
        parsed.groups[parsed.count - 1u] == 0u) {
        return -1;
    }
    *out = parsed;
    return 0;
}

/* Backward-compatible NUL-terminated entry point. */
int k3_parse(const char *text, int mode, K3Value *out)
{
    size_t length = 0u;
    if (!text) return -1;
    while (length < K3_MAX_TEXT && text[length] != '\0') ++length;
    if (length == K3_MAX_TEXT) return -1;
    return k3_parse_n(text, length, mode, out);
}

size_t k3_group_count(const K3Value *value) { return value ? value->count : 0u; }
uint16_t k3_group_at(const K3Value *value, size_t index) { return value && index < value->count ? value->groups[index] : 0u; }
uint8_t k3_group_width_at(const K3Value *value, size_t index) { return value && index < value->count ? value->widths[index] : 0u; }
int k3_has_implicit_trailing_zero(const K3Value *value) { return value ? value->implicit_trailing_zero != 0u : 0; }

int k3_canonicalize(const K3Value *value, char *out, size_t capacity)
{
    size_t count, used = 0u;
    int implicit;
    if (!value || !out || capacity == 0u || value->count > K3_MAX_GROUPS) return -1;
    out[0] = '\0';
    if (value->is_zero) {
        if (capacity < 2u) return -1;
        out[0] = '0';
        out[1] = '\0';
        return 0;
    }
    if (!value->count || value->groups[0] == 0u) return -1;
    count = value->count;
    implicit = value->implicit_trailing_zero != 0u;
    if (!implicit && count > 1u && value->groups[count - 1u] == 0u) {
        --count;
        implicit = 1;
    }
    for (size_t i = 0u; i < count; ++i) {
        char token[4];
        size_t n;
        if (value->groups[i] > 999u) return -1;
        n = (size_t)snprintf(token, sizeof(token), "%u", (unsigned)value->groups[i]);
        if (n == 0u || used + n + 1u > capacity) return -1;
        memcpy(out + used, token, n);
        used += n;
        out[used] = '\0';
        if (i + 1u < count || implicit) {
            if (used + 1u >= capacity) return -1;
            out[used++] = 'k';
            out[used] = '\0';
        }
    }
    return 0;
}

int k3_to_uint64(const K3Value *value, uint64_t *out)
{
    uint64_t result = 0u;
    if (!value || !out || value->count > K3_MAX_GROUPS) return -1;
    if (value->is_zero) {
        *out = 0u;
        return 0;
    }
    if (!value->count || value->groups[0] == 0u) return -1;
    for (size_t i = 0u; i < value->count; ++i) {
        if (value->groups[i] > 999u ||
            result > (UINT64_MAX - value->groups[i]) / UINT64_C(1000)) {
            return -1;
        }
        result = result * UINT64_C(1000) + value->groups[i];
    }
    if (value->implicit_trailing_zero) {
        if (result > UINT64_MAX / UINT64_C(1000)) return -1;
        result *= UINT64_C(1000);
    }
    *out = result;
    return 0;
}
