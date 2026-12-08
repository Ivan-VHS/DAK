#ifndef DAK_ANTHEM_BUS_H
#define DAK_ANTHEM_BUS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ANTHEM_BUS_ABI_MAJOR 1u
#define DAK_ANTHEM_BUS_ABI_MINOR 0u
#define DAK_ANTHEM_BUS_HEADER_SIZE 40u
#define DAK_ANTHEM_BUS_MAX_PAYLOAD_BYTES 16384u
#define DAK_ANTHEM_BUS_MAX_GRANTS 64u
#define DAK_ANTHEM_BUS_MAX_PACKET_BYTES \
    (DAK_ANTHEM_BUS_HEADER_SIZE + DAK_ANTHEM_BUS_MAX_PAYLOAD_BYTES)

typedef enum dak_anthem_bus_result {
    DAK_ANTHEM_BUS_OK = 0,
    DAK_ANTHEM_BUS_INVALID_ARGUMENT = 1,
    DAK_ANTHEM_BUS_TRUNCATED = 2,
    DAK_ANTHEM_BUS_BAD_MAGIC = 3,
    DAK_ANTHEM_BUS_ABI_MISMATCH = 4,
    DAK_ANTHEM_BUS_BAD_HEADER_SIZE = 5,
    DAK_ANTHEM_BUS_BAD_FLAGS = 6,
    DAK_ANTHEM_BUS_BAD_PAYLOAD_LENGTH = 7,
    DAK_ANTHEM_BUS_BAD_REQUEST_ID = 8,
    DAK_ANTHEM_BUS_BAD_SESSION_EPOCH = 9,
    DAK_ANTHEM_BUS_BAD_CAPABILITY = 10,
    DAK_ANTHEM_BUS_RESERVED_NONZERO = 11,
    DAK_ANTHEM_BUS_DENIED = 12,
    DAK_ANTHEM_BUS_TOO_MANY_GRANTS = 13,
    DAK_ANTHEM_BUS_BUFFER_TOO_SMALL = 14,
    DAK_ANTHEM_BUS_PEER_CLOSED = 15,
    DAK_ANTHEM_BUS_IO_ERROR = 16,
    DAK_ANTHEM_BUS_UNSUPPORTED = 17
} dak_anthem_bus_result;

typedef enum dak_anthem_bus_frame_flag {
    DAK_ANTHEM_BUS_FRAME_REQUEST = 1u << 0,
    DAK_ANTHEM_BUS_FRAME_RESPONSE = 1u << 1,
    DAK_ANTHEM_BUS_FRAME_EVENT = 1u << 2
} dak_anthem_bus_frame_flag;

typedef enum dak_anthem_bus_capability {
    DAK_ANTHEM_CAP_SYSTEM_IDENTITY_READ = 1u,
    DAK_ANTHEM_CAP_SYSTEM_SESSION_STATUS = 2u,
    DAK_ANTHEM_CAP_PROCESSOR_SNAPSHOT = 3u,
    DAK_ANTHEM_CAP_EVIDENCE_INSPECT = 4u,
    DAK_ANTHEM_CAP_ASSET_RENDER = 5u,
    DAK_ANTHEM_CAP_MATH_EVALUATE = 6u,
    DAK_ANTHEM_CAP_POLICY_EVALUATE = 7u
} dak_anthem_bus_capability;

typedef struct dak_anthem_bus_frame_view {
    uint32_t flags;
    uint32_t payload_bytes;
    uint64_t request_id;
    uint64_t session_epoch;
    uint32_t capability_id;
    const uint8_t *payload;
} dak_anthem_bus_frame_view;

typedef struct dak_anthem_bus_grant {
    uint32_t uid;
    uint32_t capability_id;
    uint64_t session_epoch;
    uint64_t expires_at_ns;
} dak_anthem_bus_grant;

/*
 * The 40-byte wire header is encoded explicitly in network byte order.
 * The payload is an opaque, schema-validated CBOR body owned by the caller.
 * The returned payload pointer aliases the input packet and is not retained.
 */
dak_anthem_bus_result dak_anthem_bus_encode_header(
    uint8_t output[DAK_ANTHEM_BUS_HEADER_SIZE],
    uint32_t flags,
    uint32_t payload_bytes,
    uint64_t request_id,
    uint64_t session_epoch,
    uint32_t capability_id);

dak_anthem_bus_result dak_anthem_bus_decode_packet(
    const uint8_t *packet,
    size_t packet_bytes,
    dak_anthem_bus_frame_view *output);

/* Exact UID + capability + session-epoch grants only; zero expiry is invalid. */
dak_anthem_bus_result dak_anthem_bus_authorize(
    uint32_t peer_uid,
    uint32_t capability_id,
    uint64_t session_epoch,
    uint64_t now_ns,
    const dak_anthem_bus_grant *grants,
    size_t grant_count);

#if defined(__linux__)
typedef struct dak_anthem_bus_peer_identity {
    int32_t pid;
    uint32_t uid;
    uint32_t gid;
} dak_anthem_bus_peer_identity;

/* Uses SO_PEERCRED; caller still applies the returned identity to its grant policy. */
dak_anthem_bus_result dak_anthem_bus_get_peer_identity(
    int socket_fd,
    dak_anthem_bus_peer_identity *output);

/* One complete frame per AF_UNIX/SOCK_SEQPACKET packet. */
dak_anthem_bus_result dak_anthem_bus_send_packet(
    int socket_fd,
    const uint8_t *packet,
    size_t packet_bytes);

dak_anthem_bus_result dak_anthem_bus_receive_packet(
    int socket_fd,
    uint8_t *buffer,
    size_t buffer_capacity,
    size_t *received_bytes);
#endif

#ifdef __cplusplus
}
#endif

#endif
