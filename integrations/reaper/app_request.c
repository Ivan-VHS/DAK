#include "app_request.h"

#include <limits.h>

#define DAK_REAPER_PAGE_SIZE_MIN UINT32_C(4096)
#define DAK_REAPER_PAGE_SIZE_MAX UINT32_C(65536)
#define DAK_REAPER_PERMISSION_MASK (DAK_REAPER_APP_PERMISSION_READ | \
                                    DAK_REAPER_APP_PERMISSION_WRITE | \
                                    DAK_REAPER_APP_PERMISSION_EXECUTE)

static int is_power_of_two(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int reject(DakReaperAppValidation *validation,
                  DakReaperAppStatus status) {
    validation->status = status;
    validation->reserved = 0u;
    return 0;
}

int dak_reaper_app_request_validate(
    const DakReaperAppRequestV1 *request,
    size_t supplied_size,
    DakReaperAppValidation *validation
) {
    if (validation == NULL) return 0;
    validation->status = DAK_REAPER_APP_STATUS_INVALID_ARGUMENT;
    validation->reserved = 0u;

    if (request == NULL) {
        return reject(validation, DAK_REAPER_APP_STATUS_INVALID_ARGUMENT);
    }
    if (supplied_size != sizeof *request) {
        return reject(validation, DAK_REAPER_APP_STATUS_INVALID_SIZE);
    }
    if (request->version != DAK_REAPER_APP_REQUEST_VERSION) {
        return reject(validation, DAK_REAPER_APP_STATUS_INVALID_VERSION);
    }
    if (request->request_id == 0u) {
        return reject(validation, DAK_REAPER_APP_STATUS_INVALID_IDENTITY);
    }
    if (request->capability_id == 0u) {
        return reject(validation, DAK_REAPER_APP_STATUS_MISSING_CAPABILITY);
    }
    if (request->flags != 0u || request->reserved != 0u) {
        return reject(validation, DAK_REAPER_APP_STATUS_RESERVED_BITS);
    }

    switch (request->operation) {
    case DAK_REAPER_APP_OPERATION_PROCESS_ADMIT:
        if (request->virtual_address != 0u || request->physical_address != 0u || request->length != 0u ||
            request->page_size != 0u || request->permissions != 0u) {
            return reject(validation, DAK_REAPER_APP_STATUS_INVALID_PROCESS_FIELDS);
        }
        break;

    case DAK_REAPER_APP_OPERATION_MEMORY_MAP_ADMIT:
        if (request->length == 0u ||
            request->virtual_address > UINT64_MAX - (request->length - 1u) ||
            request->physical_address > UINT64_MAX - (request->length - 1u)) {
            return reject(validation, DAK_REAPER_APP_STATUS_INVALID_MEMORY_RANGE);
        }
        if (!is_power_of_two(request->page_size) ||
            request->page_size < DAK_REAPER_PAGE_SIZE_MIN ||
            request->page_size > DAK_REAPER_PAGE_SIZE_MAX ||
            request->virtual_address % request->page_size != 0u ||
            request->physical_address % request->page_size != 0u ||
            request->length % request->page_size != 0u) {
            return reject(validation, DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT);
        }
        if (request->permissions == 0u ||
            (request->permissions & ~DAK_REAPER_PERMISSION_MASK) != 0u) {
            return reject(validation, DAK_REAPER_APP_STATUS_INVALID_PERMISSIONS);
        }
        if ((request->permissions & DAK_REAPER_APP_PERMISSION_WRITE) != 0u &&
            (request->permissions & DAK_REAPER_APP_PERMISSION_EXECUTE) != 0u) {
            return reject(validation, DAK_REAPER_APP_STATUS_FORBIDDEN_WX);
        }
        break;

    default:
        return reject(validation, DAK_REAPER_APP_STATUS_INVALID_OPERATION);
    }

    validation->status = DAK_REAPER_APP_STATUS_VALID;
    validation->reserved = 0u;
    return 1;
}
