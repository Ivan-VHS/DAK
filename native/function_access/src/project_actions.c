#include "ivh/function_access.h"
#include "foundation/app_sector.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define DAK_SECTOR_REQUEST_FIELDS 11u
#define DAK_SECTOR_REQUEST_MAX 512u

static int parse_decimal(const char *text, uint64_t *value)
{
    uint64_t parsed = 0u;
    const unsigned char *cursor = (const unsigned char *)text;

    if (text == NULL || value == NULL || *cursor == '\0') return 0;
    while (*cursor != '\0') {
        uint64_t digit;
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9') return 0;
        digit = (uint64_t)(*cursor - (unsigned char)'0');
        if (parsed > (UINT64_MAX - digit) / 10u) return 0;
        parsed = parsed * 10u + digit;
        ++cursor;
    }
    *value = parsed;
    return 1;
}

static int hex_nibble(char value, uint8_t *nibble)
{
    if (value >= '0' && value <= '9') *nibble = (uint8_t)(value - '0');
    else if (value >= 'a' && value <= 'f') *nibble = (uint8_t)(value - 'a' + 10);
    else if (value >= 'A' && value <= 'F') *nibble = (uint8_t)(value - 'A' + 10);
    else return 0;
    return 1;
}

static int parse_digest(const char *text, uint8_t digest[DAK_SECTOR_DIGEST_BYTES])
{
    size_t index;
    uint8_t high;
    uint8_t low;

    if (text == NULL || strlen(text) != DAK_SECTOR_DIGEST_BYTES * 2u) return 0;
    for (index = 0u; index < DAK_SECTOR_DIGEST_BYTES; ++index) {
        if (!hex_nibble(text[index * 2u], &high) ||
            !hex_nibble(text[index * 2u + 1u], &low)) return 0;
        digest[index] = (uint8_t)((high << 4u) | low);
    }
    return 1;
}

static int parse_sector_request(const char *request, dak_app_sector_v1 *sector,
                                uint64_t *image_bytes)
{
    char buffer[DAK_SECTOR_REQUEST_MAX];
    char *fields[DAK_SECTOR_REQUEST_FIELDS];
    uint64_t values[10];
    uint8_t digest[DAK_SECTOR_DIGEST_BYTES];
    size_t field_count = 1u;
    size_t index;
    char *cursor;

    if (request == NULL || sector == NULL || image_bytes == NULL) return 0;
    if (strlen(request) >= sizeof(buffer)) return 0;
    memcpy(buffer, request, strlen(request) + 1u);
    fields[0] = buffer;

    for (cursor = buffer; *cursor != '\0'; ++cursor) {
        if (*cursor == '|') {
            if (field_count >= DAK_SECTOR_REQUEST_FIELDS) return 0;
            *cursor = '\0';
            fields[field_count++] = cursor + 1;
        }
    }
    if (field_count != DAK_SECTOR_REQUEST_FIELDS) return 0;

    for (index = 0u; index < 8u; ++index) {
        if (!parse_decimal(fields[index], &values[index])) return 0;
    }
    if (!parse_digest(fields[8], digest) ||
        !parse_decimal(fields[9], &values[8]) ||
        !parse_decimal(fields[10], &values[9])) return 0;

    if (values[1] > UINT32_MAX || values[2] > UINT16_MAX ||
        values[3] > UINT16_MAX || values[6] > UINT32_MAX ||
        values[7] > UINT32_MAX) return 0;

    *sector = (dak_app_sector_v1){0};
    sector->app_id = values[0];
    sector->sector_id = (uint32_t)values[1];
    sector->kind = (uint16_t)values[2];
    sector->flags = (uint16_t)values[3];
    sector->offset_bytes = values[4];
    sector->length_bytes = values[5];
    sector->alignment_bytes = (uint32_t)values[6];
    sector->permissions = (uint32_t)values[7];
    memcpy(sector->digest, digest, sizeof(digest));
    sector->generation = values[8];
    *image_bytes = values[9];
    return 1;
}

int fa_project_action_available(const char *id)
{
    return id != NULL && strcmp(id, "app-sector-validate") == 0;
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    dak_app_sector_v1 sector;
    uint64_t image_bytes = 0u;
    dak_sector_status status;

    if (id == NULL || request == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(id, "app-sector-validate") != 0) {
        return FA_ACTION_NOT_AVAILABLE;
    }
    if (!parse_sector_request(request, &sector, &image_bytes)) {
        (void)snprintf(output, output_capacity,
            "Expected: app_id|sector_id|kind|flags|offset|length|alignment|permissions|digest_hex_64|generation|image_bytes");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    status = dak_sector_validate(&sector, image_bytes);
    (void)snprintf(output, output_capacity,
        "DAK app-sector validation: %s (%u). No image or device was modified.",
        status == DAK_SECTOR_OK ? "valid" : "rejected",
        (unsigned)status);
    return status == DAK_SECTOR_OK ? FA_ACTION_OK : FA_ACTION_FAILED;
}
