#include "desktop_ipc.h"
#include "dak/reaper/dabi64_desktop.h"
#include "dak/reaper/system.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SLOT_COUNT 2U
#define FRAME_CAPACITY DUCKOS_DESKTOP_IPC_MAX_FRAME_BYTES

static uint8_t owner_memory[SLOT_COUNT][FRAME_CAPACITY];
static uint8_t peer_memory[SLOT_COUNT][FRAME_CAPACITY];

static duckos_desktop_ipc_slot owner_slots[SLOT_COUNT] = {
    {owner_memory[0], FRAME_CAPACITY, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U},
    {owner_memory[1], FRAME_CAPACITY, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U}
};

static duckos_desktop_ipc_slot peer_slots[SLOT_COUNT] = {
    {peer_memory[0], FRAME_CAPACITY, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U},
    {peer_memory[1], FRAME_CAPACITY, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U}
};

static const duckos_desktop_ipc_principal owner = {11U, 3U};
static const duckos_desktop_ipc_principal peer = {22U, 8U};
static const duckos_desktop_ipc_principal outsider = {33U, 1U};

static void endpoint_init(duckos_desktop_ipc_endpoint *endpoint)
{
    memset(owner_memory, 0, sizeof(owner_memory));
    memset(peer_memory, 0, sizeof(peer_memory));
    memset(owner_slots, 0, sizeof(owner_slots));
    memset(peer_slots, 0, sizeof(peer_slots));

    for (uint32_t index = 0U; index < SLOT_COUNT; ++index) {
        owner_slots[index].storage = owner_memory[index];
        owner_slots[index].storage_capacity = FRAME_CAPACITY;
        peer_slots[index].storage = peer_memory[index];
        peer_slots[index].storage_capacity = FRAME_CAPACITY;
    }

    assert(duckos_desktop_ipc_endpoint_init(
        endpoint, 77U, owner, peer, owner_slots, SLOT_COUNT,
        peer_slots, SLOT_COUNT) == DUCKOS_DESKTOP_IPC_OK);
}

static size_t make_request(
    uint8_t *output,
    size_t capacity,
    DakSystemOperation operation,
    uint64_t sequence,
    uint64_t request_id,
    const char *payload
)
{
    DakDabi64DesktopRequestV1 request = {0};
    const size_t payload_size = strlen(payload);
    const size_t frame_size = sizeof(request) + payload_size;

    assert(output != NULL);
    assert(frame_size <= capacity);

    request.struct_size = (uint32_t)sizeof(request);
    request.abi_version = DAK_DABI64_DESKTOP_ABI_VERSION;
    request.operation = (uint16_t)operation;
    request.flags = 0U;
    request.payload_size = (uint32_t)payload_size;
    request.request_id = request_id;
    request.object_handle = 0U;
    request.sequence = sequence;

    memcpy(output, &request, sizeof(request));
    if (payload_size != 0U) {
        memcpy(output + sizeof(request), payload, payload_size);
    }
    return frame_size;
}

static void test_delivery_and_identity(void)
{
    duckos_desktop_ipc_endpoint endpoint;
    uint8_t frame[FRAME_CAPACITY];
    uint8_t output[FRAME_CAPACITY];
    size_t frame_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;
    DakDabi64DesktopRequestV1 header;

    endpoint_init(&endpoint);
    frame_size = make_request(
        frame, sizeof(frame), DAK_SYSTEM_DESKTOP_WINDOW_CREATE,
        1U, 500U, "window");

    assert(duckos_desktop_ipc_send(
        &endpoint, &outsider, frame, frame_size) ==
        DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH);
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) == DUCKOS_DESKTOP_IPC_OK);

    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, 4U, &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_BUFFER_TOO_SMALL);
    assert(received_size == frame_size);

    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sender_task_id == owner.task_id);
    assert(metadata.receiver_task_id == peer.task_id);
    assert(metadata.sequence == 1U);
    assert(metadata.request_id == 500U);
    assert(metadata.operation == (uint16_t)DAK_SYSTEM_DESKTOP_WINDOW_CREATE);

    memcpy(&header, output, sizeof(header));
    assert(dak_dabi64_desktop_request_validate(&header, received_size) ==
           DAK_DABI64_DESKTOP_STATUS_OK);

    frame_size = make_request(
        frame, sizeof(frame), DAK_SYSTEM_DESKTOP_INPUT_READ,
        1U, 501U, "event");
    assert(duckos_desktop_ipc_send(
        &endpoint, &peer, frame, frame_size) == DUCKOS_DESKTOP_IPC_OK);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &owner, output, sizeof(output), &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sender_task_id == peer.task_id);
    assert(metadata.receiver_task_id == owner.task_id);
    assert(metadata.operation == (uint16_t)DAK_SYSTEM_DESKTOP_INPUT_READ);
}

static void test_backpressure_and_sequence(void)
{
    duckos_desktop_ipc_endpoint endpoint;
    uint8_t frame[FRAME_CAPACITY];
    uint8_t output[FRAME_CAPACITY];
    size_t frame_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;

    endpoint_init(&endpoint);
    frame_size = make_request(frame, sizeof(frame),
        DAK_SYSTEM_DESKTOP_WINDOW_CREATE, 1U, 1U, "one");
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) == DUCKOS_DESKTOP_IPC_OK);

    frame_size = make_request(frame, sizeof(frame),
        DAK_SYSTEM_DESKTOP_WINDOW_CONFIGURE, 2U, 2U, "two");
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) == DUCKOS_DESKTOP_IPC_OK);

    frame_size = make_request(frame, sizeof(frame),
        DAK_SYSTEM_DESKTOP_WINDOW_FOCUS, 3U, 3U, "three");
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) == DUCKOS_DESKTOP_IPC_QUEUE_FULL);

    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sequence == 1U);

    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) == DUCKOS_DESKTOP_IPC_OK);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sequence == 2U);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.sequence == 3U);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_QUEUE_EMPTY);

    frame_size = make_request(frame, sizeof(frame),
        DAK_SYSTEM_DESKTOP_WINDOW_FOCUS, 3U, 4U, "replay");
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) ==
        DUCKOS_DESKTOP_IPC_SEQUENCE_MISMATCH);
}

static void test_frame_validation_and_close(void)
{
    duckos_desktop_ipc_endpoint endpoint;
    uint8_t frame[FRAME_CAPACITY];
    uint8_t output[FRAME_CAPACITY];
    size_t frame_size;
    size_t received_size = 0U;
    duckos_desktop_ipc_metadata metadata;
    DakDabi64DesktopRequestV1 header;

    endpoint_init(&endpoint);

    frame_size = make_request(frame, sizeof(frame),
        DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE, 1U, 1U, "display");
    memcpy(&header, frame, sizeof(header));
    header.flags = 1U;
    memcpy(frame, &header, sizeof(header));
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) ==
        DUCKOS_DESKTOP_IPC_MALFORMED_FRAME);

    frame_size = make_request(frame, sizeof(frame),
        (DakSystemOperation)0x8fffu, 1U, 2U, "unknown");
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) ==
        DUCKOS_DESKTOP_IPC_UNKNOWN_OPERATION);

    frame_size = make_request(frame, sizeof(frame),
        DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE, 1U, 3U, "display");
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) == DUCKOS_DESKTOP_IPC_OK);
    assert(duckos_desktop_ipc_receive(
        &endpoint, &peer, output, sizeof(output), &received_size, &metadata) ==
        DUCKOS_DESKTOP_IPC_OK);
    assert(metadata.operation == (uint16_t)DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE);

    assert(duckos_desktop_ipc_endpoint_close(
        &endpoint, &peer) == DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH);
    assert(duckos_desktop_ipc_endpoint_close(
        &endpoint, &owner) == DUCKOS_DESKTOP_IPC_OK);
    assert(duckos_desktop_ipc_send(
        &endpoint, &owner, frame, frame_size) == DUCKOS_DESKTOP_IPC_CLOSED);
}

int main(void)
{
    test_delivery_and_identity();
    test_backpressure_and_sequence();
    test_frame_validation_and_close();
    puts("Duck DABI64 IPC foundation tests passed");
    return 0;
}
