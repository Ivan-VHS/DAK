#include "desktop_ipc.h"

#include "dak/reaper/dabi64_desktop.h"
#include "dak/reaper/system.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define CAP DUCKOS_DESKTOP_IPC_MAX_FRAME_BYTES
#define N 2U

static uint8_t a_mem[N][CAP];
static uint8_t b_mem[N][CAP];
static duckos_desktop_ipc_slot a_slots[N];
static duckos_desktop_ipc_slot b_slots[N];

static const duckos_desktop_ipc_principal owner = {11U, 3U};
static const duckos_desktop_ipc_principal peer = {22U, 8U};
static const duckos_desktop_ipc_principal outsider = {33U, 1U};

static void init(duckos_desktop_ipc_endpoint *endpoint) {
    memset(a_mem, 0, sizeof(a_mem));
    memset(b_mem, 0, sizeof(b_mem));
    memset(a_slots, 0, sizeof(a_slots));
    memset(b_slots, 0, sizeof(b_slots));
    for (uint32_t index = 0U; index < N; ++index) {
        a_slots[index].storage = a_mem[index];
        a_slots[index].storage_capacity = CAP;
        b_slots[index].storage = b_mem[index];
        b_slots[index].storage_capacity = CAP;
    }
    assert(duckos_desktop_ipc_endpoint_init(
        endpoint, 77U, owner, peer, a_slots, N, b_slots, N
    ) == DUCKOS_DESKTOP_IPC_OK);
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
    uint16_t status,
    uint64_t request_id,
    const char *payload
) {
    DakDabi64DesktopResponseV1 response = {0};
    const size_t payload_size = strlen(payload);
    const size_t total_size = sizeof(response) + payload_size;

    assert(total_size <= capacity);
    response.struct_size = (uint32_t)sizeof(response);
    response.abi_version = DAK_DABI64_DESKTOP_ABI_VERSION;
    response.status = status;
    response.payload_size = (uint32_t)payload_size;
    response.request_id = request_id;
    memcpy(out, &response, sizeof(response));
    memcpy(out + sizeof(response), payload, payload_size);
    return total_size;
}

static void test_generic_system_operation_and_event_delivery(void) {
    duckos_desktop_ipc_endpoint endpoint;
    uint8_t frame[CAP];
    uint8_t output[CAP];
    size_t frame_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;
    DakDabi64DesktopRequestV1 header;

    init(&endpoint);
    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_FS_OPEN, 1U, 500U, "/etc/hosts"
    );

    assert(duckos_desktop_ipc_send(
        &endpoint, &outsider, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH);
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_OK);

    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, 4U, &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_BUFFER_TOO_SMALL);
    assert(received_size == frame_size);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_OK);

    assert(metadata.sender_task_id == owner.task_id);
    assert(metadata.receiver_task_id == peer.task_id);
    assert(metadata.sequence == 1U);
    assert(metadata.request_id == 500U);
    assert(metadata.message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST);
    memcpy(&header, output, sizeof(header));
    assert(dak_dabi64_desktop_request_validate(&header, received_size) ==
           DAK_DABI64_DESKTOP_STATUS_OK);

    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_CLOCK_MONOTONIC_NS,
        1U, 501U, ""
    );
    assert(duckos_desktop_ipc_send_message_admitted(
        &endpoint, &peer, frame, frame_size,
        DUCKOS_DESKTOP_IPC_MESSAGE_EVENT, NULL, NULL
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &owner, output, sizeof(output), &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sender_task_id == peer.task_id);
    assert(metadata.receiver_task_id == owner.task_id);
    assert(metadata.message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_EVENT);
}

static void test_backpressure_and_sequence(void) {
    duckos_desktop_ipc_endpoint endpoint;
    uint8_t frame[CAP];
    uint8_t output[CAP];
    size_t frame_size;
    size_t received_size;
    duckos_desktop_ipc_metadata metadata;

    init(&endpoint);
    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_PROCESS_CURRENT_ID,
        1U, 1U, ""
    );
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_OK);

    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_NET_RESOLVE,
        2U, 2U, "example.invalid"
    );
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_OK);

    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_FS_STAT,
        3U, 3U, "/"
    );
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_QUEUE_FULL);

    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sequence == 1U);
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_OK);

    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sequence == 2U);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sequence == 3U);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_QUEUE_EMPTY);

    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_FS_STAT,
        3U, 4U, "replay"
    );
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_SEQUENCE_MISMATCH);
}

static void test_response_frame_and_validation(void) {
    duckos_desktop_ipc_endpoint endpoint;
    uint8_t frame[CAP];
    uint8_t output[CAP];
    size_t frame_size;
    size_t received_size;
    duckos_desktop_ipc_metadata metadata;
    DakDabi64DesktopResponseV1 response;

    init(&endpoint);
    frame_size = make_response(
        frame, sizeof(frame), DAK_DABI64_DESKTOP_STATUS_OK, 700U, "done"
    );
    assert(duckos_desktop_ipc_send_message_admitted(
        &endpoint, &peer, frame, frame_size,
        DUCKOS_DESKTOP_IPC_MESSAGE_RESPONSE, NULL, NULL
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &owner, output, sizeof(output), &received_size, &metadata
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_RESPONSE);
    assert(metadata.request_id == 700U);
    assert(metadata.sequence == 0U);
    assert(metadata.operation == 0U);
    memcpy(&response, output, sizeof(response));
    assert(dak_dabi64_desktop_response_validate(&response, received_size) ==
           DAK_DABI64_DESKTOP_STATUS_OK);

    frame_size = make_request(
        frame, sizeof(frame), UINT16_C(0xffff), 1U, 701U, "unknown"
    );
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_UNKNOWN_OPERATION);

    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_DESKTOP_WINDOW_CREATE,
        1U, 702U, "bad"
    );
    DakDabi64DesktopRequestV1 request;
    memcpy(&request, frame, sizeof(request));
    request.flags = 1U;
    memcpy(frame, &request, sizeof(request));
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_MALFORMED_FRAME);
}

static void test_close_is_owner_only(void) {
    duckos_desktop_ipc_endpoint endpoint;
    uint8_t frame[CAP];
    size_t frame_size;

    init(&endpoint);
    frame_size = make_request(
        frame, sizeof(frame), (uint16_t)DAK_SYSTEM_DESKTOP_WINDOW_CREATE,
        1U, 900U, "window"
    );
    assert(duckos_desktop_ipc_endpoint_close(
        &endpoint, &peer
    ) == DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH);
    assert(duckos_desktop_ipc_endpoint_close(
        &endpoint, &owner
    ) == DUCKOS_DESKTOP_IPC_OK);
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size
    ) == DUCKOS_DESKTOP_IPC_CLOSED);
}

int main(void) {
    test_generic_system_operation_and_event_delivery();
    test_backpressure_and_sequence();
    test_response_frame_and_validation();
    test_close_is_owner_only();
    puts("DAK DABI64 system IPC transport tests passed");
    return 0;
}
