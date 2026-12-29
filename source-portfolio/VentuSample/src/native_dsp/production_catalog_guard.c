#include "production_catalog_guard.h"

#include <stddef.h>
#include <stdint.h>

#define VENTU_PRODUCTION_ID_MAX_BYTES 64u

static int is_valid_utf8(const unsigned char *text, size_t length) {
    size_t index = 0u;

    while (index < length) {
        const unsigned char lead = text[index];
        size_t width = 0u;

        if (lead <= 0x7Fu) {
            width = 1u;
        } else if (lead >= 0xC2u && lead <= 0xDFu) {
            width = 2u;
        } else if (lead >= 0xE0u && lead <= 0xEFu) {
            width = 3u;
        } else if (lead >= 0xF0u && lead <= 0xF4u) {
            width = 4u;
        } else {
            return 0;
        }

        if (width > length - index) return 0;
        for (size_t offset = 1u; offset < width; ++offset) {
            const unsigned char next = text[index + offset];
            if ((next & 0xC0u) != 0x80u) return 0;
            if (offset == 1u) {
                if (lead == 0xE0u && next < 0xA0u) return 0;
                if (lead == 0xEDu && next > 0x9Fu) return 0;
                if (lead == 0xF0u && next < 0x90u) return 0;
                if (lead == 0xF4u && next > 0x8Fu) return 0;
            }
        }
        index += width;
    }

    return 1;
}

VentuProductionIdStatus ventu_production_id_validate(const char *id, size_t length) {
    size_t hyphen = SIZE_MAX;

    if (id == NULL || length == 0u) return VENTU_PRODUCTION_ID_EMPTY;
    if (length > VENTU_PRODUCTION_ID_MAX_BYTES) return VENTU_PRODUCTION_ID_TOO_LONG;
    if (!is_valid_utf8((const unsigned char *)id, length))
        return VENTU_PRODUCTION_ID_INVALID_UTF8;

    for (size_t index = 0u; index < length; ++index) {
        const unsigned char value = (unsigned char)id[index];
        if (value >= 0x80u) continue;
        if (value == (unsigned char)'-') {
            if (hyphen != SIZE_MAX) return VENTU_PRODUCTION_ID_INVALID_SYNTAX;
            hyphen = index;
        } else if (!((value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
                     (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
                     (value >= (unsigned char)'0' && value <= (unsigned char)'9'))) {
            return VENTU_PRODUCTION_ID_INVALID_SYNTAX;
        }
    }

    if (hyphen == SIZE_MAX || hyphen == 0u || length - hyphen != 3u ||
        id[hyphen + 1u] < '0' || id[hyphen + 1u] > '9' ||
        id[hyphen + 2u] < '0' || id[hyphen + 2u] > '9') {
        return VENTU_PRODUCTION_ID_INVALID_SYNTAX;
    }

    return VENTU_PRODUCTION_ID_OK;
}

uint32_t ventu_production_id_hash(const char *id, size_t length) {
    uint32_t hash = UINT32_C(2166136261);

    if (ventu_production_id_validate(id, length) != VENTU_PRODUCTION_ID_OK)
        return 0u;

    for (size_t index = 0u; index < length; ++index) {
        hash ^= (uint32_t)(unsigned char)id[index];
        hash *= UINT32_C(16777619);
    }
    return hash;
}
