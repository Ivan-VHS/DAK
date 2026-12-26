#include "dak/ipc/ipc_bus.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_endpoint_acl_and_owner_receive(void)
{
    dak_ipc_bus bus;
    dak_ipc_endpoint_handle endpoint;
    dak_ipc_message message;
    const char payload[] = "hello service";

    CHECK(dak_ipc_bus_init(&bus) == DAK_IPC_OK);
    CHECK(dak_ipc_endpoint_create(&bus, 100u, "service.files", 4u, &endpoint) ==
          DAK_IPC_OK);
    CHECK(dak_ipc_endpoint_grant_sender(&bus, 200u, endpoint, 7u) ==
          DAK_IPC_PERMISSION_DENIED);
    CHECK(dak_ipc_send(&bus, 7u, endpoint, 10u, 1u,
                       payload, sizeof(payload) - 1u) ==
          DAK_IPC_PERMISSION_DENIED);
    CHECK(dak_ipc_endpoint_grant_sender(&bus, 100u, endpoint, 7u) == DAK_IPC_OK);
    CHECK(dak_ipc_send(&bus, 7u, endpoint, 10u, 1u,
                       payload, sizeof(payload) - 1u) == DAK_IPC_OK);
    CHECK(dak_ipc_endpoint_pending(&bus, 100u, endpoint) == 1u);
    CHECK(dak_ipc_receive(&bus, 7u, endpoint, &message) == DAK_IPC_PERMISSION_DENIED);
    CHECK(dak_ipc_receive(&bus, 100u, endpoint, &message) == DAK_IPC_OK);
    CHECK(message.sender_process == 7u && message.message_type == 1u);
    CHECK(message.payload_bytes == sizeof(payload) - 1u);
    CHECK(memcmp(message.payload, payload, message.payload_bytes) == 0);
    CHECK(dak_ipc_receive(&bus, 100u, endpoint, &message) == DAK_IPC_QUEUE_EMPTY);
    return 1;
}

static int test_bounded_queue_and_sender_revocation(void)
{
    dak_ipc_bus bus;
    dak_ipc_endpoint_handle endpoint;
    dak_ipc_message message;
    uint32_t payload = UINT32_C(0x12345678);

    CHECK(dak_ipc_bus_init(&bus) == DAK_IPC_OK);
    CHECK(dak_ipc_endpoint_create(&bus, 100u, "service.audio", 2u, &endpoint) ==
          DAK_IPC_OK);
    CHECK(dak_ipc_send(&bus, 100u, endpoint, 1u, 1u, &payload, sizeof(payload)) ==
          DAK_IPC_OK);
    CHECK(dak_ipc_send(&bus, 100u, endpoint, 2u, 2u, &payload, sizeof(payload)) ==
          DAK_IPC_OK);
    CHECK(dak_ipc_send(&bus, 100u, endpoint, 3u, 3u, &payload, sizeof(payload)) ==
          DAK_IPC_QUEUE_FULL);
    CHECK(dak_ipc_receive(&bus, 100u, endpoint, &message) == DAK_IPC_OK);
    CHECK(message.sequence == 1u && message.message_type == 1u);
    CHECK(dak_ipc_endpoint_grant_sender(&bus, 100u, endpoint, 200u) == DAK_IPC_OK);
    CHECK(dak_ipc_send(&bus, 200u, endpoint, 4u, 4u, &payload, sizeof(payload)) ==
          DAK_IPC_OK);
    CHECK(dak_ipc_endpoint_revoke_sender(&bus, 100u, endpoint, 200u) == DAK_IPC_OK);
    CHECK(dak_ipc_send(&bus, 200u, endpoint, 5u, 5u, &payload, sizeof(payload)) ==
          DAK_IPC_PERMISSION_DENIED);
    CHECK(dak_ipc_endpoint_pending(&bus, 100u, endpoint) == 2u);
    return 1;
}

static int test_handles_capacity_and_payload_bounds(void)
{
    dak_ipc_bus bus;
    dak_ipc_endpoint_handle handles[DAK_IPC_MAX_ENDPOINTS];
    dak_ipc_endpoint_handle extra;
    dak_ipc_message message;
    uint8_t too_large[DAK_IPC_PAYLOAD_BYTES + 1u] = {0};

    CHECK(dak_ipc_bus_init(&bus) == DAK_IPC_OK);
    for (uint32_t i = 0u; i < DAK_IPC_MAX_ENDPOINTS; ++i) {
        char label[DAK_IPC_LABEL_BYTES];
        (void)snprintf(label, sizeof(label), "service.%u", i);
        CHECK(dak_ipc_endpoint_create(&bus, 100u + i, label, 1u,
                                      &handles[i]) == DAK_IPC_OK);
    }
    CHECK(dak_ipc_endpoint_create(&bus, 999u, "service.extra", 1u, &extra) ==
          DAK_IPC_CAPACITY);
    CHECK(dak_ipc_send(&bus, 100u, handles[0], 1u, 1u, too_large,
                       sizeof(too_large)) == DAK_IPC_INVALID_ARGUMENT);
    CHECK(dak_ipc_endpoint_close(&bus, 999u, handles[0]) ==
          DAK_IPC_PERMISSION_DENIED);
    CHECK(dak_ipc_endpoint_close(&bus, 100u, handles[0]) == DAK_IPC_OK);
    CHECK(dak_ipc_send(&bus, 100u, handles[0], 2u, 1u, NULL, 0u) ==
          DAK_IPC_STALE_HANDLE);
    CHECK(dak_ipc_receive(&bus, 100u, handles[0], &message) ==
          DAK_IPC_STALE_HANDLE);
    return 1;
}

static int test_duplicate_labels_and_invalid_arguments(void)
{
    dak_ipc_bus bus;
    dak_ipc_endpoint_handle first;
    dak_ipc_endpoint_handle second;
    CHECK(dak_ipc_bus_init(&bus) == DAK_IPC_OK);
    CHECK(dak_ipc_endpoint_create(&bus, 42u, "service.net", 4u, &first) == DAK_IPC_OK);
    CHECK(dak_ipc_endpoint_create(&bus, 42u, "service.net", 4u, &second) ==
          DAK_IPC_ALREADY_EXISTS);
    CHECK(dak_ipc_endpoint_create(&bus, 42u, "../unsafe", 4u, &second) ==
          DAK_IPC_INVALID_ARGUMENT);
    CHECK(dak_ipc_endpoint_create(&bus, 42u, "service.net", 0u, &second) ==
          DAK_IPC_INVALID_ARGUMENT);
    CHECK(dak_ipc_endpoint_close(&bus, 42u, first) == DAK_IPC_OK);
    return 1;
}

int main(void)
{
    if (!test_endpoint_acl_and_owner_receive() ||
        !test_bounded_queue_and_sender_revocation() ||
        !test_handles_capacity_and_payload_bounds() ||
        !test_duplicate_labels_and_invalid_arguments()) {
        return 1;
    }
    (void)puts("Duck bounded IPC tests passed");
    return 0;
}
