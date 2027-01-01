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


uint32_t dak_reaper_provider_abi_compatible_v1(uint32_t requested_abi) {
    return requested_abi == DAK_REAPER_APP_REQUEST_VERSION ? UINT32_C(1) : UINT32_C(0);
}

int32_t dak_reaper_process_admit_v1(uint64_t request_id, uint64_t capability_id) {
    DakReaperAppRequestV1 request = {0};
    DakReaperAppValidation validation = {0};
    request.version = DAK_REAPER_APP_REQUEST_VERSION;
    request.operation = DAK_REAPER_APP_OPERATION_PROCESS_ADMIT;
    request.request_id = request_id;
    request.capability_id = capability_id;
    (void)dak_reaper_app_request_validate(&request, sizeof request, &validation);
    return (int32_t)validation.status;
}

int32_t dak_reaper_memory_map_validate_v1(
    uint64_t request_id,
    uint64_t capability_id,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint64_t length,
    uint32_t page_size,
    uint32_t permissions
) {
    DakReaperAppRequestV1 request = {0};
    DakReaperAppValidation validation = {0};
    request.version = DAK_REAPER_APP_REQUEST_VERSION;
    request.operation = DAK_REAPER_APP_OPERATION_MEMORY_MAP_ADMIT;
    request.request_id = request_id;
    request.capability_id = capability_id;
    request.virtual_address = virtual_address;
    request.physical_address = physical_address;
    request.length = length;
    request.page_size = page_size;
    request.permissions = permissions;
    (void)dak_reaper_app_request_validate(&request, sizeof request, &validation);
    return (int32_t)validation.status;
}


#include "reaper/provider_sdk_v1.h"

static ReaperTypedStatus dak_process_admit_handler(
    void *, const ReaperTypedValue *arguments, size_t count, ReaperTypedValue *result
) {
    if (arguments == NULL || result == NULL || count != 2U ||
        arguments[0].kind != REAPER_TYPED_U64 || arguments[1].kind != REAPER_TYPED_U64)
        return REAPER_TYPED_INVALID_ARGUMENT;
    result->kind = REAPER_TYPED_I64;
    result->flags = 0U;
    result->as.i64 = dak_reaper_process_admit_v1(
        arguments[0].as.u64, arguments[1].as.u64);
    return REAPER_TYPED_OK;
}

int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host) {
    static const ReaperTypedArgumentSpec args[] = {
        {.kind = REAPER_TYPED_U64}, {.kind = REAPER_TYPED_U64}
    };
    static const ReaperTypedOperationSpec operation = {
        .domain = "process", .name = "admit",
        .abi_major = 1U, .abi_minor = 0U, .required_capabilities = 0U,
        .arguments = args, .argument_count = 2U,
        .result = {.kind = REAPER_TYPED_I64},
        .handler = dak_process_admit_handler, .context = NULL
    };
    static const ReaperProviderExportV1 provider_export = {
        .struct_size = (uint32_t)sizeof(ReaperProviderExportV1),
        .contract_suffix = "process.admit",
        .domain = "process", .name = "admit",
        .abi_major = 1U, .abi_minor = 0U, .effects = 0U,
        .operation = &operation
    };
    if (host == NULL || host->struct_size < (uint32_t)sizeof(*host) ||
        host->abi_version != REAPER_PROVIDER_SDK_ABI_VERSION ||
        host->identity == NULL || host->register_export == NULL)
        return REAPER_PROVIDER_SDK_ABI_MISMATCH;
    return host->register_export(host->context, &provider_export);
}
