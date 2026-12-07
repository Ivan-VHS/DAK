#include "ivh/function_access.h"
#include "foundation/app_sector.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int parse_sector_request(const char *request, dak_app_sector_v1 *sector,
                                uint64_t *image_bytes)
{
    unsigned long long app_id;
    unsigned long long offset;
    unsigned long long length;
    unsigned long long generation;
    unsigned long long image_size;
    unsigned sector_id;
    unsigned kind;
    unsigned alignment;
    unsigned permissions;

    if (request == NULL || sector == NULL || image_bytes == NULL ||
        sscanf(request, "%llu|%u|%u|%llu|%llu|%u|%u|%llu|%llu",
               &app_id, &sector_id, &kind, &offset, &length,
               &alignment, &permissions, &generation, &image_size) != 9) {
        return 0;
    }
    if (kind > UINT16_MAX || alignment > UINT32_MAX ||
        permissions > UINT32_MAX) {
        return 0;
    }

    *sector = (dak_app_sector_v1){0};
    sector->app_id = (uint64_t)app_id;
    sector->sector_id = (uint32_t)sector_id;
    sector->kind = (uint16_t)kind;
    sector->offset_bytes = (uint64_t)offset;
    sector->length_bytes = (uint64_t)length;
    sector->alignment_bytes = (uint32_t)alignment;
    sector->permissions = (uint32_t)permissions;
    sector->generation = (uint64_t)generation;
    *image_bytes = (uint64_t)image_size;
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
            "Expected: app_id|sector_id|kind|offset|length|alignment|permissions|generation|image_bytes");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    status = dak_sector_validate(&sector, image_bytes);
    (void)snprintf(output, output_capacity,
        "DAK app-sector validation: %s (%u). No image or device was modified.",
        status == DAK_SECTOR_OK ? "valid" : "rejected",
        (unsigned)status);
    return status == DAK_SECTOR_OK ? FA_ACTION_OK : FA_ACTION_FAILED;
}
