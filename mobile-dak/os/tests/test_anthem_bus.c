#include "dak_anthem_bus.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#if defined(__linux__)
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

static size_t make_packet(uint8_t *packet, const uint8_t *payload, size_t payload_bytes)
{
    assert(payload_bytes <= DAK_ANTHEM_BUS_MAX_PAYLOAD_BYTES);
    assert(dak_anthem_bus_encode_header(
        packet,
        DAK_ANTHEM_BUS_FRAME_REQUEST,
        (uint32_t)payload_bytes,
        UINT64_C(91),
        UINT64_C(7),
        (uint32_t)DAK_ANTHEM_CAP_SYSTEM_IDENTITY_READ) == DAK_ANTHEM_BUS_OK);
    if (payload_bytes != 0u) {
        memcpy(packet + DAK_ANTHEM_BUS_HEADER_SIZE, payload, payload_bytes);
    }
    return (size_t)DAK_ANTHEM_BUS_HEADER_SIZE + payload_bytes;
}

static void test_encode_decode_round_trip(void)
{
    uint8_t packet[DAK_ANTHEM_BUS_MAX_PACKET_BYTES];
    const uint8_t payload[] = { 0xA1u, 0x01u, 0x02u };
    dak_anthem_bus_frame_view view;
    const size_t packet_bytes = make_packet(packet, payload, sizeof(payload));

    assert(dak_anthem_bus_decode_packet(packet, packet_bytes, &view) == DAK_ANTHEM_BUS_OK);
    assert(view.flags == (uint32_t)DAK_ANTHEM_BUS_FRAME_REQUEST);
    assert(view.payload_bytes == (uint32_t)sizeof(payload));
    assert(view.request_id == UINT64_C(91));
    assert(view.session_epoch == UINT64_C(7));
    assert(view.capability_id == (uint32_t)DAK_ANTHEM_CAP_SYSTEM_IDENTITY_READ);
    assert(memcmp(view.payload, payload, sizeof(payload)) == 0);
}

static void test_empty_payload_and_invalid_arguments(void)
{
    uint8_t packet[DAK_ANTHEM_BUS_HEADER_SIZE];
    dak_anthem_bus_frame_view view;

    assert(dak_anthem_bus_encode_header(
        packet, DAK_ANTHEM_BUS_FRAME_EVENT, 0u, 0u, 1u,
        (uint32_t)DAK_ANTHEM_CAP_SYSTEM_SESSION_STATUS) == DAK_ANTHEM_BUS_OK);
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_OK);
    assert(view.payload_bytes == 0u);
    assert(view.payload == packet + DAK_ANTHEM_BUS_HEADER_SIZE);
    assert(dak_anthem_bus_encode_header(NULL, 0u, 0u, 0u, 0u, 0u) == DAK_ANTHEM_BUS_INVALID_ARGUMENT);
    assert(dak_anthem_bus_decode_packet(NULL, 0u, &view) == DAK_ANTHEM_BUS_INVALID_ARGUMENT);
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), NULL) == DAK_ANTHEM_BUS_INVALID_ARGUMENT);
}

static void test_bad_magic_and_abi(void)
{
    uint8_t packet[DAK_ANTHEM_BUS_HEADER_SIZE];
    dak_anthem_bus_frame_view view;

    (void)make_packet(packet, NULL, 0u);
    packet[0] = (uint8_t)'X';
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_BAD_MAGIC);
    (void)make_packet(packet, NULL, 0u);
    packet[4] = 2u;
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_ABI_MISMATCH);
    (void)make_packet(packet, NULL, 0u);
    packet[5] = 1u;
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_ABI_MISMATCH);
}

static void test_header_and_reserved_fields(void)
{
    uint8_t packet[DAK_ANTHEM_BUS_HEADER_SIZE];
    dak_anthem_bus_frame_view view;

    (void)make_packet(packet, NULL, 0u);
    packet[7] = (uint8_t)(DAK_ANTHEM_BUS_HEADER_SIZE - 1u);
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_BAD_HEADER_SIZE);
    (void)make_packet(packet, NULL, 0u);
    packet[39] = 1u;
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_RESERVED_NONZERO);
}

static void test_envelope_rejections(void)
{
    uint8_t packet[DAK_ANTHEM_BUS_HEADER_SIZE];
    dak_anthem_bus_frame_view view;

    assert(dak_anthem_bus_encode_header(packet, 0u, 0u, 1u, 1u, 1u) == DAK_ANTHEM_BUS_BAD_FLAGS);
    assert(dak_anthem_bus_encode_header(packet, 3u, 0u, 1u, 1u, 1u) == DAK_ANTHEM_BUS_BAD_FLAGS);
    assert(dak_anthem_bus_encode_header(packet, 1u, DAK_ANTHEM_BUS_MAX_PAYLOAD_BYTES + 1u, 1u, 1u, 1u) == DAK_ANTHEM_BUS_BAD_PAYLOAD_LENGTH);
    assert(dak_anthem_bus_encode_header(packet, 1u, 0u, 0u, 1u, 1u) == DAK_ANTHEM_BUS_BAD_REQUEST_ID);
    assert(dak_anthem_bus_encode_header(packet, 4u, 0u, 1u, 1u, 1u) == DAK_ANTHEM_BUS_BAD_REQUEST_ID);
    assert(dak_anthem_bus_encode_header(packet, 1u, 0u, 1u, 0u, 1u) == DAK_ANTHEM_BUS_BAD_SESSION_EPOCH);
    assert(dak_anthem_bus_encode_header(packet, 1u, 0u, 1u, 1u, 99u) == DAK_ANTHEM_BUS_BAD_CAPABILITY);

    (void)make_packet(packet, NULL, 0u);
    packet[15] = 1u;
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_TRUNCATED);
    (void)make_packet(packet, NULL, 0u);
    memset(packet + 16, 0, 8u);
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_BAD_REQUEST_ID);
    (void)make_packet(packet, NULL, 0u);
    memset(packet + 24, 0, 8u);
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_BAD_SESSION_EPOCH);
    (void)make_packet(packet, NULL, 0u);
    packet[35] = 99u;
    assert(dak_anthem_bus_decode_packet(packet, sizeof(packet), &view) == DAK_ANTHEM_BUS_BAD_CAPABILITY);
}

static void test_payload_length_is_exact(void)
{
    uint8_t packet[DAK_ANTHEM_BUS_MAX_PACKET_BYTES];
    uint8_t payload[3] = { 1u, 2u, 3u };
    dak_anthem_bus_frame_view view;
    size_t packet_bytes = make_packet(packet, payload, sizeof(payload));

    assert(dak_anthem_bus_decode_packet(packet, packet_bytes - 1u, &view) == DAK_ANTHEM_BUS_TRUNCATED);
    packet[15] = 2u;
    assert(dak_anthem_bus_decode_packet(packet, packet_bytes, &view) == DAK_ANTHEM_BUS_BAD_PAYLOAD_LENGTH);
    packet[15] = 3u;
    packet[packet_bytes] = 0u;
    assert(dak_anthem_bus_decode_packet(packet, packet_bytes + 1u, &view) == DAK_ANTHEM_BUS_BAD_PAYLOAD_LENGTH);
}

static void test_grant_authorization(void)
{
    const dak_anthem_bus_grant grant = {
        .uid = 1000u,
        .capability_id = (uint32_t)DAK_ANTHEM_CAP_PROCESSOR_SNAPSHOT,
        .session_epoch = 9u,
        .expires_at_ns = UINT64_C(5000)
    };

    assert(dak_anthem_bus_authorize(1000u, grant.capability_id, 9u, 4999u, &grant, 1u) == DAK_ANTHEM_BUS_OK);
    assert(dak_anthem_bus_authorize(1001u, grant.capability_id, 9u, 4999u, &grant, 1u) == DAK_ANTHEM_BUS_DENIED);
    assert(dak_anthem_bus_authorize(1000u, grant.capability_id, 10u, 4999u, &grant, 1u) == DAK_ANTHEM_BUS_DENIED);
    assert(dak_anthem_bus_authorize(1000u, grant.capability_id, 9u, 5000u, &grant, 1u) == DAK_ANTHEM_BUS_DENIED);
    assert(dak_anthem_bus_authorize(1000u, grant.capability_id, 9u, 1000u, NULL, 0u) == DAK_ANTHEM_BUS_DENIED);
    assert(dak_anthem_bus_authorize(1000u, grant.capability_id, 9u, 1000u, NULL, 1u) == DAK_ANTHEM_BUS_INVALID_ARGUMENT);
    assert(dak_anthem_bus_authorize(1000u, grant.capability_id, 9u, 1000u, &grant, DAK_ANTHEM_BUS_MAX_GRANTS + 1u) == DAK_ANTHEM_BUS_TOO_MANY_GRANTS);
    assert(dak_anthem_bus_authorize(1000u, 0u, 9u, 1000u, &grant, 1u) == DAK_ANTHEM_BUS_INVALID_ARGUMENT);
}

#if defined(__linux__)
static void test_socket_packet_transport_and_peer_credentials(void)
{
    int sockets[2] = { -1, -1 };
    uint8_t packet[DAK_ANTHEM_BUS_HEADER_SIZE + 2u];
    uint8_t received[DAK_ANTHEM_BUS_MAX_PACKET_BYTES];
    uint8_t too_small[DAK_ANTHEM_BUS_HEADER_SIZE];
    dak_anthem_bus_peer_identity peer;
    dak_anthem_bus_frame_view view;
    size_t received_bytes = 0u;
    const uint8_t payload[2] = { 0xA0u, 0x00u };
    const size_t packet_bytes = make_packet(packet, payload, sizeof(payload));

    assert(socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sockets) == 0);
    assert(dak_anthem_bus_get_peer_identity(sockets[0], &peer) == DAK_ANTHEM_BUS_OK);
    assert(peer.pid == (int32_t)getpid());
    assert(peer.uid == (uint32_t)getuid());
    assert(peer.gid == (uint32_t)getgid());

    assert(dak_anthem_bus_send_packet(sockets[0], packet, packet_bytes) == DAK_ANTHEM_BUS_OK);
    assert(dak_anthem_bus_receive_packet(sockets[1], received, sizeof(received), &received_bytes) == DAK_ANTHEM_BUS_OK);
    assert(received_bytes == packet_bytes);
    assert(dak_anthem_bus_decode_packet(received, received_bytes, &view) == DAK_ANTHEM_BUS_OK);
    assert(view.payload_bytes == 2u);
    assert(memcmp(view.payload, payload, sizeof(payload)) == 0);

    assert(dak_anthem_bus_send_packet(sockets[0], packet, packet_bytes) == DAK_ANTHEM_BUS_OK);
    assert(dak_anthem_bus_receive_packet(sockets[1], too_small, sizeof(too_small), &received_bytes) == DAK_ANTHEM_BUS_BUFFER_TOO_SMALL);
    assert(received_bytes == 0u);

    assert(dak_anthem_bus_send_packet(-1, packet, packet_bytes) == DAK_ANTHEM_BUS_INVALID_ARGUMENT);
    assert(dak_anthem_bus_get_peer_identity(-1, &peer) == DAK_ANTHEM_BUS_INVALID_ARGUMENT);
    (void)close(sockets[0]);
    (void)close(sockets[1]);
}
#endif

int main(void)
{
    test_encode_decode_round_trip();
    test_empty_payload_and_invalid_arguments();
    test_bad_magic_and_abi();
    test_header_and_reserved_fields();
    test_envelope_rejections();
    test_payload_length_is_exact();
    test_grant_authorization();
#if defined(__linux__)
    test_socket_packet_transport_and_peer_credentials();
#endif
    (void)puts("DAK ANTHEM bus protocol tests: ok");
    return 0;
}
