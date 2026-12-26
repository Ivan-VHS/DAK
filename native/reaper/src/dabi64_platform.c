#include "dak/reaper/dabi64_platform.h"

#include <limits.h>
#include <string.h>

static int value_as_u64(const DakDabi64Value *value, uint64_t *out) {
    if (value == NULL || out == NULL ||
        value->kind != DAK_DABI64_VALUE_I64 ||
        value->flags != 0u || value->length != 0u) {
        return 0;
    }
    memcpy(out, &value->payload, sizeof(*out));
    return 1;
}

static DakDabi64Status platform_invoke(
    const DakDabi64HostV1 *host,
    const DakDabi64Value *arguments,
    uint64_t argument_count,
    DakDabi64Value *result
) {
    const DakDabi64PlatformCallV1 *call;
    DakPlatformDomainV1 domain;
    uint64_t raw_domain;
    uint64_t request_id;
    uint64_t sequence;
    DakPlatformTicketV1 ticket;
    DakPlatformSnapshotV1 snapshot;
    DakPlatformStatusV1 platform_status;
    int64_t *encoded = NULL;

    if (host == NULL || result == NULL ||
        argument_count != DAK_DABI64_PLATFORM_ARGUMENT_COUNT ||
        arguments == NULL || host->context == NULL) {
        return DAK_DABI64_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof(*result));

    if (!value_as_u64(&arguments[0], &raw_domain)) {
        return DAK_DABI64_INVALID_VALUE;
    }
    if (!value_as_u64(&arguments[1], &request_id) ||
        !value_as_u64(&arguments[2], &sequence) ||
        raw_domain == 0u || raw_domain > DAK_PLATFORM_MAX_DOMAINS ||
        request_id == 0u || request_id > UINT32_MAX ||
        sequence == 0u || sequence > UINT32_MAX) {
        return DAK_DABI64_INVALID_VALUE;
    }
    domain = (DakPlatformDomainV1)raw_domain;
    if (dak_platform_domain_object_id(domain) == 0u) {
        return DAK_DABI64_EXECUTION_ERROR;
    }

    call = (const DakDabi64PlatformCallV1 *)host->context;
    if (call->abi_version != DAK_DABI64_PLATFORM_MODULE_ABI ||
        call->struct_size != (uint32_t)sizeof(*call) ||
        call->authority == NULL || call->providers == NULL) {
        return DAK_DABI64_INVALID_ARGUMENT;
    }

    platform_status = dak_platform_authorize_read(
        call->authority, domain, sequence, &ticket);
    if (platform_status != DAK_PLATFORM_OK) {
        return DAK_DABI64_EXECUTION_ERROR;
    }

    platform_status = dak_platform_provider_read_snapshot(
        call->providers, domain, &snapshot);
    if (platform_status != DAK_PLATFORM_OK) {
        (void)dak_platform_abort_read(call->authority, ticket);
        return DAK_DABI64_EXECUTION_ERROR;
    }
    if (snapshot.metric_count > DAK_PLATFORM_METRIC_CAPACITY ||
        snapshot.generation > DAK_PLATFORM_MAX_SAFE_INTEGER) {
        (void)dak_platform_abort_read(call->authority, ticket);
        return DAK_DABI64_INVALID_VALUE;
    }

    encoded = (int64_t *)host->allocate(
        host->context,
        DAK_DABI64_PLATFORM_RESULT_I64_COUNT * (uint64_t)sizeof(*encoded),
        (uint64_t)_Alignof(int64_t));
    if (encoded == NULL) {
        (void)dak_platform_abort_read(call->authority, ticket);
        return DAK_DABI64_OUT_OF_MEMORY;
    }
    memset(encoded, 0,
           DAK_DABI64_PLATFORM_RESULT_I64_COUNT * sizeof(*encoded));

    encoded[0] = (int64_t)DAK_PLATFORM_ABI_VERSION;
    encoded[1] = (int64_t)domain;
    encoded[2] = (int64_t)request_id;
    encoded[3] = (int64_t)snapshot.generation;
    encoded[4] = (int64_t)snapshot.metric_count;
    for (uint32_t index = 0u; index < snapshot.metric_count; ++index) {
        if (snapshot.metrics[index] > DAK_PLATFORM_MAX_SAFE_INTEGER) {
            host->release(host->context, encoded);
            (void)dak_platform_abort_read(call->authority, ticket);
            return DAK_DABI64_INVALID_VALUE;
        }
        encoded[5u + index] = (int64_t)snapshot.metrics[index];
    }

    platform_status = dak_platform_commit_read(
        call->authority, ticket, sizeof(DakPlatformSnapshotV1));
    if (platform_status != DAK_PLATFORM_OK) {
        host->release(host->context, encoded);
        (void)dak_platform_abort_read(call->authority, ticket);
        return DAK_DABI64_EXECUTION_ERROR;
    }

    result->kind = DAK_DABI64_VALUE_ARRAY_I64;
    result->flags = DAK_DABI64_VALUE_OWNED;
    result->payload = (uint64_t)(uintptr_t)encoded;
    result->length = DAK_DABI64_PLATFORM_RESULT_I64_COUNT;
    return DAK_DABI64_OK;
}

static const DakDabi64ModuleV1 PLATFORM_MODULE = {
    DAK_DABI64_ABI_VERSION,
    (uint32_t)sizeof(DakDabi64ModuleV1),
    "duck.platform.snapshot.read",
    0u,
    0u,
    NULL,
    platform_invoke,
    NULL
};

_Static_assert(sizeof(DakDabi64PlatformRequestV1) == 32u,
               "DABI64 platform request v1 layout changed");

static void *system_bridge_allocate(
    void *context, uint64_t size, uint64_t alignment
) {
    DakDabi64PlatformSystemContextV1 *bridge =
        (DakDabi64PlatformSystemContextV1 *)context;
    if (bridge == NULL || bridge->allocate == NULL) return NULL;
    return bridge->allocate(bridge->allocation_context, size, alignment);
}

static void system_bridge_release(void *context, void *allocation) {
    DakDabi64PlatformSystemContextV1 *bridge =
        (DakDabi64PlatformSystemContextV1 *)context;
    if (bridge != NULL && bridge->release != NULL) {
        bridge->release(bridge->allocation_context, allocation);
    }
}

static void system_bridge_log(
    void *context, uint32_t level, const char *message, uint64_t length
) {
    DakDabi64PlatformSystemContextV1 *bridge =
        (DakDabi64PlatformSystemContextV1 *)context;
    if (bridge != NULL && bridge->log != NULL) {
        bridge->log(bridge->allocation_context, level, message, length);
    }
}

static DakDabi64Value platform_argument(uint64_t value) {
    DakDabi64Value result = {0};
    result.kind = DAK_DABI64_VALUE_I64;
    memcpy(&result.payload, &value, sizeof(value));
    return result;
}

/*
 * Trusted DakSystemDispatch adapter. dak_system_invoke() performs the outer
 * DAK_SYSTEM_CAP_PLATFORM_READ check; the DABI64 module then reserves the
 * domain-specific kernel capability from the current task's Capability Ledger.
 */
int dak_dabi64_platform_system_dispatch(
    void *context,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    DakDabi64PlatformSystemContextV1 *bridge =
        (DakDabi64PlatformSystemContextV1 *)context;
    DakDabi64PlatformRequestV1 request_copy;
    const DakDabi64PlatformRequestV1 *request = &request_copy;
    DakDabi64HostV1 host;
    DakDabi64Value arguments[3];
    DakDabi64Value result = {0};
    DakDabi64Status status;
    uint64_t encoded_bytes;

    if (output_size == NULL) return -1;
    *output_size = 0u;
    if (operation != DAK_SYSTEM_PLATFORM_SNAPSHOT_READ ||
        bridge == NULL || input == NULL || output == NULL ||
        input_size != sizeof(DakDabi64PlatformRequestV1) ||
        output_capacity < DAK_DABI64_PLATFORM_RESULT_I64_COUNT * sizeof(int64_t) ||
        bridge->platform_call.abi_version != DAK_DABI64_PLATFORM_MODULE_ABI ||
        bridge->platform_call.struct_size !=
            (uint32_t)sizeof(DakDabi64PlatformCallV1) ||
        bridge->platform_call.authority == NULL ||
        bridge->platform_call.providers == NULL ||
        bridge->allocate == NULL || bridge->release == NULL) {
        return -1;
    }
    memcpy(&request_copy, input, sizeof(request_copy));
    if (request->abi_version != DAK_DABI64_PLATFORM_MODULE_ABI ||
        request->struct_size != (uint32_t)sizeof(*request) ||
        request->reserved != 0u ||
        request->domain == DAK_PLATFORM_DOMAIN_INVALID ||
        request->domain > DAK_PLATFORM_MAX_DOMAINS ||
        request->request_id == 0u || request->request_id > UINT32_MAX ||
        request->sequence == 0u || request->sequence > UINT32_MAX) {
        return -1;
    }

    host.abi_version = DAK_DABI64_ABI_VERSION;
    host.struct_size = (uint32_t)sizeof(host);
    host.context = bridge;
    host.allocate = system_bridge_allocate;
    host.release = system_bridge_release;
    host.log = system_bridge_log;

    arguments[0] = platform_argument((uint64_t)request->domain);
    arguments[1] = platform_argument(request->request_id);
    arguments[2] = platform_argument(request->sequence);

    status = dak_dabi64_invoke(
        &host, dak_dabi64_platform_module_v1(), arguments, 3u, &result);
    if (status != DAK_DABI64_OK ||
        result.kind != DAK_DABI64_VALUE_ARRAY_I64 ||
        result.flags != DAK_DABI64_VALUE_OWNED ||
        result.length != DAK_DABI64_PLATFORM_RESULT_I64_COUNT ||
        result.payload == 0u) {
        dak_dabi64_value_release(&host, &result);
        return -1;
    }

    encoded_bytes = result.length * (uint64_t)sizeof(int64_t);
    if (encoded_bytes > (uint64_t)output_capacity || encoded_bytes > (uint64_t)SIZE_MAX) {
        dak_dabi64_value_release(&host, &result);
        return -1;
    }
    memcpy(output, (const void *)(uintptr_t)result.payload, (size_t)encoded_bytes);
    *output_size = (size_t)encoded_bytes;
    dak_dabi64_value_release(&host, &result);
    return 0;
}

const DakDabi64ModuleV1 *dak_dabi64_platform_module_v1(void) {
    return &PLATFORM_MODULE;
}
