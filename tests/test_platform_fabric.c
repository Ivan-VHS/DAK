#include "platform_fabric.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <string.h>

static const dak_capability_principal authority = {1u, 1u};
static const dak_capability_principal client = {2u, 3u};
static dak_capability_ledger ledger;

typedef struct {
    uint32_t calls;
    int fail;
    int overflow;
} mock_provider_state;

static int32_t mock_provider(void *context, const dak_platform_host_request *request,
                             dak_platform_host_response *response) {
    mock_provider_state *state = (mock_provider_state *)context;
    ++state->calls;
    if (state->fail) return -1;
    if (request->operation == DAK_PLATFORM_DEVICE_ENUMERATE) {
        static const char devices[] = "pci0";
        if (state->overflow) {
            response->output_size = request->output_capacity + 1u;
            response->bytes_used = 9u;
            return 0;
        }
        assert(request->output_capacity >= sizeof devices - 1u);
        memcpy(request->output, devices, sizeof devices - 1u);
        response->output_size = (uint32_t)(sizeof devices - 1u);
        response->bytes_used = sizeof devices - 1u;
        response->result = 17;
        return 0;
    }
    if (request->operation == DAK_PLATFORM_CLOCK_MONOTONIC) {
        response->result = 123456u;
        return 0;
    }
    return -2;
}

static dak_capability_handle issue(uint32_t resource_type, uint64_t rights,
                                   uint64_t object_id, uint64_t object_generation,
                                   uint64_t byte_quota) {
    dak_capability_grant grant = {0};
    dak_capability_handle handle = {0};
    grant.resource_type = resource_type;
    grant.object_id = object_id;
    grant.object_generation = object_generation;
    grant.rights = rights;
    grant.range_begin = 0u;
    grant.range_end = 4096u;
    grant.byte_quota = byte_quota;
    grant.operation_quota = 8u;
    grant.expires_at = 1000u;
    assert(dak_capability_issue_root(&ledger, authority, client, &grant, 1u, &handle) == DAK_CAPABILITY_OK);
    return handle;
}

static void request_init(dak_platform_request *request, dak_capability_handle capability,
                         uint32_t operation, uint32_t resource_type,
                         uint64_t sequence, uint64_t range_bytes) {
    memset(request, 0, sizeof *request);
    request->operation = operation;
    request->capability = capability;
    request->caller = client;
    request->resource_type = resource_type;
    request->object_id = 42u;
    request->object_generation = 7u;
    request->range_begin = 0u;
    request->range_bytes = range_bytes;
    request->sequence = sequence;
    request->now = 2u;
}

int main(void) {
    mock_provider_state provider_state = {0u, 0, 0};
    dak_platform_fabric fabric;
    dak_platform_request request;
    dak_platform_response response;
    dak_capability_handle device_cap;
    dak_capability_view view;
    char output[16] = {0};

    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) == DAK_CAPABILITY_OK);
    device_cap = issue(DAK_RESOURCE_DEVICE, DAK_CAP_READ | DAK_CAP_OBSERVE,
                       42u, 7u, 128u);
    assert(dak_platform_fabric_init(&fabric, &ledger, mock_provider, &provider_state, 1024u) == DAK_PLATFORM_OK);
    assert(dak_platform_operation_count() == DAK_PLATFORM_OPERATION_COUNT);
    assert(dak_platform_operation_find(DAK_PLATFORM_DRIVER_BIND) != NULL);
    assert(dak_platform_operation_find(UINT32_MAX) == NULL);

    request_init(&request, device_cap, DAK_PLATFORM_DEVICE_ENUMERATE, DAK_RESOURCE_DEVICE, 1u, 16u);
    request.output = output;
    request.output_capacity = sizeof output;
    memset(&response, 0, sizeof response);
    assert(dak_platform_invoke(&fabric, &request, &response) == DAK_PLATFORM_OK);
    assert(response.result == 17);
    assert(response.output_size == 4u);
    assert(response.bytes_committed == 4u);
    assert(memcmp(output, "pci0", 4u) == 0);
    assert(provider_state.calls == 1u);
    assert(dak_capability_query(&ledger, device_cap, client, &view) == DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 124u);
    assert(view.next_sequence == 2u);

    /* The same observation grant cannot bind a driver or enter the provider. */
    request_init(&request, device_cap, DAK_PLATFORM_DRIVER_BIND, DAK_RESOURCE_DEVICE, 2u, 0u);
    assert(dak_platform_invoke(&fabric, &request, &response) == DAK_PLATFORM_CAPABILITY_DENIED);
    assert(provider_state.calls == 1u);

    /* A provider failure aborts the reservation and returns the quota. */
    request_init(&request, device_cap, DAK_PLATFORM_DEVICE_ENUMERATE, DAK_RESOURCE_DEVICE, 2u, 16u);
    request.output = output;
    request.output_capacity = sizeof output;
    provider_state.fail = 1;
    assert(dak_platform_invoke(&fabric, &request, &response) == DAK_PLATFORM_PROVIDER_FAILURE);
    provider_state.fail = 0;
    assert(dak_capability_query(&ledger, device_cap, client, &view) == DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 124u);
    assert(view.next_sequence == 3u);

    /* Detect a provider that lies about result sizes before committing quota. */
    request_init(&request, device_cap, DAK_PLATFORM_DEVICE_ENUMERATE, DAK_RESOURCE_DEVICE, 3u, 8u);
    request.output = output;
    request.output_capacity = 4u;
    provider_state.overflow = 1;
    assert(dak_platform_invoke(&fabric, &request, &response) == DAK_PLATFORM_PROVIDER_CONTRACT_VIOLATION);
    provider_state.overflow = 0;
    assert(dak_capability_query(&ledger, device_cap, client, &view) == DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 124u);

    /* A device grant cannot be replayed as a graphics-resource grant. */
    request_init(&request, device_cap, DAK_PLATFORM_GPU_SUBMIT, DAK_RESOURCE_GRAPHICS, 4u, 0u);
    assert(dak_platform_invoke(&fabric, &request, &response) == DAK_PLATFORM_RESOURCE_MISMATCH);

    assert(fabric.metrics.calls_total == 5u);
    assert(fabric.metrics.calls_denied >= 1u);
    assert(fabric.metrics.calls_failed >= 3u);
    assert(fabric.metrics.bytes_committed == 4u);
    assert(strcmp(dak_platform_status_name(DAK_PLATFORM_OK), "ok") == 0);
    return 0;
}
