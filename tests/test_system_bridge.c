#include "system_bridge.h"

#include "dak/reaper/dabi64_desktop.h"
#include "dak/reaper/system.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define SLOT_COUNT 2U
#define ENDPOINT_ID UINT64_C(77)
#define ENDPOINT_GENERATION UINT64_C(5)
#define EXPIRY UINT64_C(100000)

static dak_capability_ledger ledger;
static DakSystemBridge bridge;
static duckos_desktop_ipc_endpoint endpoint;
static uint8_t owner_memory[SLOT_COUNT][DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
static uint8_t peer_memory[SLOT_COUNT][DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
static duckos_desktop_ipc_slot owner_slots[SLOT_COUNT];
static duckos_desktop_ipc_slot peer_slots[SLOT_COUNT];

static const dak_capability_principal authority = {1U, 1U};
static const duckos_desktop_ipc_principal owner = {10U, 7U};
static const duckos_desktop_ipc_principal peer = {20U, 3U};

static dak_capability_handle owner_submit;
static dak_capability_handle owner_read;
static dak_capability_handle peer_submit;
static dak_capability_handle peer_read;

static dak_capability_handle issue_capability(
    const duckos_desktop_ipc_principal *principal,
    uint64_t rights
) {
    dak_capability_grant grant = {0};
    dak_capability_handle handle = {0};
    const dak_capability_principal cap_owner = {
        principal->task_id, principal->generation
    };

    grant.resource_type = DAK_RESOURCE_IPC_ENDPOINT;
    grant.object_id = ENDPOINT_ID;
    grant.object_generation = ENDPOINT_GENERATION;
    grant.rights = rights;
    grant.range_begin = 0U;
    grant.range_end = DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES;
    grant.byte_quota = UINT64_C(16) * 1024U * 1024U;
    grant.operation_quota = 128U;
    grant.expires_at = EXPIRY;

    assert(dak_capability_issue_root(
        &ledger, authority, cap_owner, &grant, 1U, &handle
    ) == DAK_CAPABILITY_OK);
    return handle;
}

static void setup(void) {
    memset(&bridge, 0, sizeof(bridge));
    memset(&endpoint, 0, sizeof(endpoint));
    memset(owner_memory, 0, sizeof(owner_memory));
    memset(peer_memory, 0, sizeof(peer_memory));
    memset(owner_slots, 0, sizeof(owner_slots));
    memset(peer_slots, 0, sizeof(peer_slots));

    assert(dak_capability_ledger_init(&ledger, 1U, authority, NULL) ==
           DAK_CAPABILITY_OK);

    owner_submit = issue_capability(&owner, DAK_CAP_SUBMIT);
    owner_read = issue_capability(&owner, DAK_CAP_READ);
    peer_submit = issue_capability(&peer, DAK_CAP_SUBMIT);
    peer_read = issue_capability(&peer, DAK_CAP_READ);

    for (uint32_t index = 0U; index < SLOT_COUNT; ++index) {
        owner_slots[index].storage = owner_memory[index];
        owner_slots[index].storage_capacity =
            DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES;
        peer_slots[index].storage = peer_memory[index];
        peer_slots[index].storage_capacity =
            DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES;
    }

    assert(duckos_desktop_ipc_endpoint_init(
        &endpoint, ENDPOINT_ID, owner, peer,
        owner_slots, SLOT_COUNT, peer_slots, SLOT_COUNT
    ) == DUCKOS_DESKTOP_IPC_OK);

    assert(dak_system_bridge_init(
        &bridge, &endpoint, &ledger, ENDPOINT_GENERATION,
        owner_submit, owner_read, peer_submit, peer_read
    ) == DAK_SYSTEM_BRIDGE_OK);
}

static size_t make_request(
    uint8_t *out,
    size_t capacity,
    uint16_t operation,
    uint64_t sequence,
    uint64_t request_id,
    const char *payload
) {
    DakDabi64DesktopRequestV1 request = {0};
    const size_t payload_size = strlen(payload);
    const size_t total_size = sizeof(request) + payload_size;

    assert(total_size <= capacity);
    request.struct_size = (uint32_t)sizeof(request);
    request.abi_version = DAK_DABI64_DESKTOP_ABI_VERSION;
    request.operation = operation;
    request.payload_size = (uint32_t)payload_size;
    request.request_id = request_id;
    request.sequence = sequence;
    memcpy(out, &request, sizeof(request));
    memcpy(out + sizeof(request), payload, payload_size);
    return total_size;
}

static size_t make_response(
    uint8_t *out,
    size_t capacity,
    uint64_t request_id,
    const char *payload
) {
    DakDabi64DesktopResponseV1 response = {0};
    const size_t payload_size = strlen(payload);
    const size_t total_size = sizeof(response) + payload_size;

    assert(total_size <= capacity);
    response.struct_size = (uint32_t)sizeof(response);
    response.abi_version = DAK_DABI64_DESKTOP_ABI_VERSION;
    response.status = DAK_DABI64_DESKTOP_STATUS_OK;
    response.payload_size = (uint32_t)payload_size;
    response.request_id = request_id;
    memcpy(out, &response, sizeof(response));
    memcpy(out + sizeof(response), payload, payload_size);
    return total_size;
}

static void test_request_response_round_trip(void) {
    uint8_t request[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    uint8_t response[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    uint8_t received[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t request_size;
    size_t response_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;

    setup();
    request_size = make_request(
        request, sizeof(request), (uint16_t)DAK_SYSTEM_FS_OPEN,
        1U, 1001U, "/etc/hosts"
    );

    assert(dak_system_bridge_send_request(
        &bridge, &owner, request, request_size, 10U, 100U
    ) == DAK_SYSTEM_BRIDGE_OK);

    assert(dak_system_bridge_receive(
        &bridge, &peer, received, sizeof(received), &received_size,
        &metadata, 11U
    ) == DAK_SYSTEM_BRIDGE_OK);
    assert(metadata.message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST);
    assert(metadata.request_id == 1001U);
    assert(received_size == request_size);

    response_size = make_response(
        response, sizeof(response), 1001U, "opened"
    );
    assert(dak_system_bridge_send_response(
        &bridge, &peer, response, response_size, 12U
    ) == DAK_SYSTEM_BRIDGE_OK);

    assert(dak_system_bridge_receive(
        &bridge, &owner, received, sizeof(received), &received_size,
        &metadata, 13U
    ) == DAK_SYSTEM_BRIDGE_OK);
    assert(metadata.message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_RESPONSE);
    assert(metadata.request_id == 1001U);
    assert(received_size == response_size);
    assert(dak_system_bridge_send_response(
        &bridge, &peer, response, response_size, 14U
    ) == DAK_SYSTEM_BRIDGE_UNMATCHED_RESPONSE);
}

static void test_events_are_one_way_and_capability_gated(void) {
    uint8_t event[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    uint8_t received[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t event_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;

    setup();
    event_size = make_request(
        event, sizeof(event), (uint16_t)DAK_SYSTEM_CLOCK_MONOTONIC_NS,
        1U, 2001U, "tick"
    );
    assert(dak_system_bridge_send_event(
        &bridge, &owner, event, event_size, 10U
    ) == DAK_SYSTEM_BRIDGE_OK);
    assert(dak_system_bridge_receive(
        &bridge, &peer, received, sizeof(received), &received_size,
        &metadata, 11U
    ) == DAK_SYSTEM_BRIDGE_OK);
    uint8_t response[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    const size_t response_size = make_response(
        response, sizeof(response), 2001U, "event-reply"
    );
    assert(metadata.message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_EVENT);
    assert(metadata.request_id == 2001U);
    assert(dak_system_bridge_send_response(
        &bridge, &peer, response, response_size, 12U
    ) == DAK_SYSTEM_BRIDGE_UNMATCHED_RESPONSE);
}

static void test_revoked_capability_never_publishes_message(void) {
    uint8_t event[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t event_size;
    uint32_t revoked = 0U;

    setup();
    assert(dak_capability_revoke_as_authority(
        &ledger, authority, owner_submit, 10U, &revoked
    ) == DAK_CAPABILITY_OK);
    assert(revoked == 1U);

    event_size = make_request(
        event, sizeof(event), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        1U, 3001U, ""
    );
    assert(dak_system_bridge_send_event(
        &bridge, &owner, event, event_size, 11U
    ) == DAK_SYSTEM_BRIDGE_INVALID_CAPABILITY);
    assert(endpoint.outbound[0].count == 0U);
    assert(endpoint.last_sequence[0] == 0U);
}

static void test_queue_full_does_not_consume_capability_quota(void) {
    uint8_t event[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t event_size;
    dak_capability_view before;
    dak_capability_view after;

    setup();
    for (uint64_t sequence = 1U; sequence <= SLOT_COUNT; ++sequence) {
        event_size = make_request(
            event, sizeof(event), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
            sequence, 4000U + sequence, ""
        );
        assert(dak_system_bridge_send_event(
            &bridge, &owner, event, event_size, 10U
        ) == DAK_SYSTEM_BRIDGE_OK);
    }

    assert(dak_capability_query(
        &ledger, owner_submit,
        (dak_capability_principal){owner.task_id, owner.generation},
        &before
    ) == DAK_CAPABILITY_OK);

    event_size = make_request(
        event, sizeof(event), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        SLOT_COUNT + 1U, 4999U, ""
    );
    assert(dak_system_bridge_send_event(
        &bridge, &owner, event, event_size, 10U
    ) == DAK_SYSTEM_BRIDGE_QUEUE_FULL);

    assert(dak_capability_query(
        &ledger, owner_submit,
        (dak_capability_principal){owner.task_id, owner.generation},
        &after
    ) == DAK_CAPABILITY_OK);
    assert(after.operations_remaining == before.operations_remaining);
    assert(after.bytes_remaining == before.bytes_remaining);
    assert(after.next_sequence == before.next_sequence);
}

static void test_read_capability_denial_preserves_queued_frame(void) {
    uint8_t event[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    uint8_t received[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t event_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;
    uint32_t revoked = 0U;

    setup();
    event_size = make_request(
        event, sizeof(event), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        1U, 5001U, ""
    );
    assert(dak_system_bridge_send_event(
        &bridge, &owner, event, event_size, 10U
    ) == DAK_SYSTEM_BRIDGE_OK);

    assert(dak_capability_revoke_as_authority(
        &ledger, authority, peer_read, 11U, &revoked
    ) == DAK_CAPABILITY_OK);
    assert(revoked == 1U);

    assert(dak_system_bridge_receive(
        &bridge, &peer, received, sizeof(received), &received_size,
        &metadata, 12U
    ) == DAK_SYSTEM_BRIDGE_INVALID_CAPABILITY);
    assert(endpoint.outbound[0].count == 1U);
}

static void test_late_response_is_consumed_and_zeroed(void) {
    uint8_t request[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    uint8_t response[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    uint8_t received[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t request_size;
    size_t response_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;

    setup();
    request_size = make_request(
        request, sizeof(request), (uint16_t)DAK_SYSTEM_FS_STAT,
        1U, 6001U, "/"
    );
    assert(dak_system_bridge_send_request(
        &bridge, &owner, request, request_size, 10U, 20U
    ) == DAK_SYSTEM_BRIDGE_OK);
    assert(dak_system_bridge_receive(
        &bridge, &peer, received, sizeof(received), &received_size,
        &metadata, 11U
    ) == DAK_SYSTEM_BRIDGE_OK);

    response_size = make_response(
        response, sizeof(response), 6001U, "late"
    );
    assert(dak_system_bridge_send_response(
        &bridge, &peer, response, response_size, 12U
    ) == DAK_SYSTEM_BRIDGE_OK);

    memset(received, 0xa5, sizeof(received));
    assert(dak_system_bridge_receive(
        &bridge, &owner, received, sizeof(received), &received_size,
        &metadata, 20U
    ) == DAK_SYSTEM_BRIDGE_REQUEST_TIMEOUT);
    assert(received_size == 0U);
    assert(metadata.message_kind == 0U);
    for (size_t index = 0U; index < response_size; ++index) {
        assert(received[index] == 0U);
    }
    assert(endpoint.outbound[1].count == 0U);
}

static void test_pending_table_and_duplicate_request_limits(void) {
    uint8_t request[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    uint8_t received[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t request_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;

    setup();
    for (uint64_t sequence = 1U;
         sequence <= DAK_SYSTEM_BRIDGE_MAX_PENDING;
         ++sequence) {
        request_size = make_request(
            request, sizeof(request), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
            sequence, 7000U + sequence, ""
        );
        assert(dak_system_bridge_send_request(
            &bridge, &owner, request, request_size, 10U, EXPIRY
        ) == DAK_SYSTEM_BRIDGE_OK);
        assert(dak_system_bridge_receive(
            &bridge, &peer, received, sizeof(received), &received_size,
            &metadata, 11U
        ) == DAK_SYSTEM_BRIDGE_OK);
    }

    request_size = make_request(
        request, sizeof(request), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        DAK_SYSTEM_BRIDGE_MAX_PENDING + 1U, 9999U, ""
    );
    assert(dak_system_bridge_send_request(
        &bridge, &owner, request, request_size, 12U, EXPIRY
    ) == DAK_SYSTEM_BRIDGE_PENDING_TABLE_FULL);

    setup();
    request_size = make_request(
        request, sizeof(request), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        1U, 8001U, ""
    );
    assert(dak_system_bridge_send_request(
        &bridge, &owner, request, request_size, 10U, EXPIRY
    ) == DAK_SYSTEM_BRIDGE_OK);
    request_size = make_request(
        request, sizeof(request), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        2U, 8001U, ""
    );
    assert(dak_system_bridge_send_request(
        &bridge, &owner, request, request_size, 10U, EXPIRY
    ) == DAK_SYSTEM_BRIDGE_DUPLICATE_REQUEST);
}

static void test_sequence_and_unknown_operation_fail_closed(void) {
    uint8_t request[DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES];
    size_t request_size;

    setup();
    request_size = make_request(
        request, sizeof(request), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        2U, 9001U, ""
    );
    assert(dak_system_bridge_send_event(
        &bridge, &owner, request, request_size, 10U
    ) == DAK_SYSTEM_BRIDGE_SEQUENCE_MISMATCH);

    request_size = make_request(
        request, sizeof(request), UINT16_C(0xffff), 1U, 9002U, ""
    );
    assert(dak_system_bridge_send_event(
        &bridge, &owner, request, request_size, 10U
    ) == DAK_SYSTEM_BRIDGE_UNKNOWN_OPERATION);
}

int main(void) {
    test_request_response_round_trip();
    test_events_are_one_way_and_capability_gated();
    test_revoked_capability_never_publishes_message();
    test_queue_full_does_not_consume_capability_quota();
    test_read_capability_denial_preserves_queued_frame();
    test_late_response_is_consumed_and_zeroed();
    test_pending_table_and_duplicate_request_limits();
    test_sequence_and_unknown_operation_fail_closed();
    puts("DAK system bridge v1: native capability and DABI64 tests passed");
    return 0;
}
