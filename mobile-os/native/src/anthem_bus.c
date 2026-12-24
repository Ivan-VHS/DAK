#define _GNU_SOURCE
#include "dak_anthem_bus.h"

#include <limits.h>
#include <string.h>

#if defined(__linux__)
#include <errno.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

static const uint8_t bus_magic[4] = { 'A', 'T', 'M', 'B' };

enum {
    OFFSET_MAGIC = 0,
    OFFSET_MAJOR = 4,
    OFFSET_MINOR = 5,
    OFFSET_HEADER_BYTES = 6,
    OFFSET_FLAGS = 8,
    OFFSET_PAYLOAD_BYTES = 12,
    OFFSET_REQUEST_ID = 16,
    OFFSET_SESSION_EPOCH = 24,
    OFFSET_CAPABILITY_ID = 32,
    OFFSET_RESERVED = 36
};

static uint16_t read_u16_be(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
}

static uint32_t read_u32_be(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24) |
        ((uint32_t)bytes[1] << 16) |
        ((uint32_t)bytes[2] << 8) |
        (uint32_t)bytes[3];
}

static uint64_t read_u64_be(const uint8_t *bytes)
{
    return ((uint64_t)read_u32_be(bytes) << 32) |
        (uint64_t)read_u32_be(bytes + 4);
}

static void write_u16_be(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)(value >> 8);
    bytes[1] = (uint8_t)value;
}

static void write_u32_be(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value >> 24);
    bytes[1] = (uint8_t)(value >> 16);
    bytes[2] = (uint8_t)(value >> 8);
    bytes[3] = (uint8_t)value;
}

static void write_u64_be(uint8_t *bytes, uint64_t value)
{
    write_u32_be(bytes, (uint32_t)(value >> 32));
    write_u32_be(bytes + 4, (uint32_t)value);
}

static int valid_capability(uint32_t capability_id)
{
    return capability_id >= (uint32_t)DAK_ANTHEM_CAP_SYSTEM_IDENTITY_READ &&
        capability_id <= (uint32_t)DAK_ANTHEM_CAP_POLICY_EVALUATE;
}

static dak_anthem_bus_result validate_envelope(
    uint32_t flags,
    uint32_t payload_bytes,
    uint64_t request_id,
    uint64_t session_epoch,
    uint32_t capability_id)
{
    if (flags != (uint32_t)DAK_ANTHEM_BUS_FRAME_REQUEST &&
        flags != (uint32_t)DAK_ANTHEM_BUS_FRAME_RESPONSE &&
        flags != (uint32_t)DAK_ANTHEM_BUS_FRAME_EVENT) {
        return DAK_ANTHEM_BUS_BAD_FLAGS;
    }
    if (payload_bytes > DAK_ANTHEM_BUS_MAX_PAYLOAD_BYTES) {
        return DAK_ANTHEM_BUS_BAD_PAYLOAD_LENGTH;
    }
    if ((flags == (uint32_t)DAK_ANTHEM_BUS_FRAME_EVENT && request_id != 0u) ||
        (flags != (uint32_t)DAK_ANTHEM_BUS_FRAME_EVENT && request_id == 0u)) {
        return DAK_ANTHEM_BUS_BAD_REQUEST_ID;
    }
    if (session_epoch == 0u) {
        return DAK_ANTHEM_BUS_BAD_SESSION_EPOCH;
    }
    if (!valid_capability(capability_id)) {
        return DAK_ANTHEM_BUS_BAD_CAPABILITY;
    }
    return DAK_ANTHEM_BUS_OK;
}

dak_anthem_bus_result dak_anthem_bus_encode_header(
    uint8_t output[DAK_ANTHEM_BUS_HEADER_SIZE],
    uint32_t flags,
    uint32_t payload_bytes,
    uint64_t request_id,
    uint64_t session_epoch,
    uint32_t capability_id)
{
    dak_anthem_bus_result result;

    if (output == NULL) {
        return DAK_ANTHEM_BUS_INVALID_ARGUMENT;
    }
    result = validate_envelope(flags, payload_bytes, request_id, session_epoch, capability_id);
    if (result != DAK_ANTHEM_BUS_OK) {
        return result;
    }

    memset(output, 0, DAK_ANTHEM_BUS_HEADER_SIZE);
    memcpy(output + OFFSET_MAGIC, bus_magic, sizeof(bus_magic));
    output[OFFSET_MAJOR] = (uint8_t)DAK_ANTHEM_BUS_ABI_MAJOR;
    output[OFFSET_MINOR] = (uint8_t)DAK_ANTHEM_BUS_ABI_MINOR;
    write_u16_be(output + OFFSET_HEADER_BYTES, (uint16_t)DAK_ANTHEM_BUS_HEADER_SIZE);
    write_u32_be(output + OFFSET_FLAGS, flags);
    write_u32_be(output + OFFSET_PAYLOAD_BYTES, payload_bytes);
    write_u64_be(output + OFFSET_REQUEST_ID, request_id);
    write_u64_be(output + OFFSET_SESSION_EPOCH, session_epoch);
    write_u32_be(output + OFFSET_CAPABILITY_ID, capability_id);
    return DAK_ANTHEM_BUS_OK;
}

dak_anthem_bus_result dak_anthem_bus_decode_packet(
    const uint8_t *packet,
    size_t packet_bytes,
    dak_anthem_bus_frame_view *output)
{
    uint32_t flags;
    uint32_t payload_bytes;
    uint64_t request_id;
    uint64_t session_epoch;
    uint32_t capability_id;
    dak_anthem_bus_result result;

    if (packet == NULL || output == NULL) {
        return DAK_ANTHEM_BUS_INVALID_ARGUMENT;
    }
    if (packet_bytes < DAK_ANTHEM_BUS_HEADER_SIZE) {
        return DAK_ANTHEM_BUS_TRUNCATED;
    }
    if (memcmp(packet + OFFSET_MAGIC, bus_magic, sizeof(bus_magic)) != 0) {
        return DAK_ANTHEM_BUS_BAD_MAGIC;
    }
    if (packet[OFFSET_MAJOR] != (uint8_t)DAK_ANTHEM_BUS_ABI_MAJOR ||
        packet[OFFSET_MINOR] > (uint8_t)DAK_ANTHEM_BUS_ABI_MINOR) {
        return DAK_ANTHEM_BUS_ABI_MISMATCH;
    }
    if (read_u16_be(packet + OFFSET_HEADER_BYTES) != (uint16_t)DAK_ANTHEM_BUS_HEADER_SIZE) {
        return DAK_ANTHEM_BUS_BAD_HEADER_SIZE;
    }
    if (read_u32_be(packet + OFFSET_RESERVED) != 0u) {
        return DAK_ANTHEM_BUS_RESERVED_NONZERO;
    }

    flags = read_u32_be(packet + OFFSET_FLAGS);
    payload_bytes = read_u32_be(packet + OFFSET_PAYLOAD_BYTES);
    request_id = read_u64_be(packet + OFFSET_REQUEST_ID);
    session_epoch = read_u64_be(packet + OFFSET_SESSION_EPOCH);
    capability_id = read_u32_be(packet + OFFSET_CAPABILITY_ID);

    result = validate_envelope(flags, payload_bytes, request_id, session_epoch, capability_id);
    if (result != DAK_ANTHEM_BUS_OK) {
        return result;
    }

    /* The payload is bounded, so this addition cannot overflow size_t. */
    if (packet_bytes < (size_t)DAK_ANTHEM_BUS_HEADER_SIZE + (size_t)payload_bytes) {
        return DAK_ANTHEM_BUS_TRUNCATED;
    }
    if (packet_bytes != (size_t)DAK_ANTHEM_BUS_HEADER_SIZE + (size_t)payload_bytes) {
        return DAK_ANTHEM_BUS_BAD_PAYLOAD_LENGTH;
    }

    output->flags = flags;
    output->payload_bytes = payload_bytes;
    output->request_id = request_id;
    output->session_epoch = session_epoch;
    output->capability_id = capability_id;
    output->payload = packet + DAK_ANTHEM_BUS_HEADER_SIZE;
    return DAK_ANTHEM_BUS_OK;
}

dak_anthem_bus_result dak_anthem_bus_authorize(
    uint32_t peer_uid,
    uint32_t capability_id,
    uint64_t session_epoch,
    uint64_t now_ns,
    const dak_anthem_bus_grant *grants,
    size_t grant_count)
{
    size_t index;

    if (!valid_capability(capability_id) || session_epoch == 0u || now_ns == 0u ||
        (grant_count != 0u && grants == NULL)) {
        return DAK_ANTHEM_BUS_INVALID_ARGUMENT;
    }
    if (grant_count > DAK_ANTHEM_BUS_MAX_GRANTS) {
        return DAK_ANTHEM_BUS_TOO_MANY_GRANTS;
    }

    for (index = 0u; index < grant_count; ++index) {
        const dak_anthem_bus_grant *grant = &grants[index];
        if (grant->uid == peer_uid && grant->capability_id == capability_id &&
            grant->session_epoch == session_epoch && grant->expires_at_ns != 0u &&
            now_ns < grant->expires_at_ns) {
            return DAK_ANTHEM_BUS_OK;
        }
    }
    return DAK_ANTHEM_BUS_DENIED;
}

#if defined(__linux__)
dak_anthem_bus_result dak_anthem_bus_get_peer_identity(
    int socket_fd,
    dak_anthem_bus_peer_identity *output)
{
    struct ucred credentials;
    socklen_t credentials_size = (socklen_t)sizeof(credentials);

    if (socket_fd < 0 || output == NULL) {
        return DAK_ANTHEM_BUS_INVALID_ARGUMENT;
    }
    memset(&credentials, 0, sizeof(credentials));
    if (getsockopt(socket_fd, SOL_SOCKET, SO_PEERCRED, &credentials, &credentials_size) != 0) {
        return DAK_ANTHEM_BUS_IO_ERROR;
    }
    if (credentials_size != (socklen_t)sizeof(credentials) || credentials.pid <= 0) {
        return DAK_ANTHEM_BUS_IO_ERROR;
    }
    output->pid = (int32_t)credentials.pid;
    output->uid = (uint32_t)credentials.uid;
    output->gid = (uint32_t)credentials.gid;
    return DAK_ANTHEM_BUS_OK;
}

dak_anthem_bus_result dak_anthem_bus_send_packet(
    int socket_fd,
    const uint8_t *packet,
    size_t packet_bytes)
{
    dak_anthem_bus_frame_view view;
    dak_anthem_bus_result result;
    ssize_t sent;

    if (socket_fd < 0 || packet == NULL) {
        return DAK_ANTHEM_BUS_INVALID_ARGUMENT;
    }
    result = dak_anthem_bus_decode_packet(packet, packet_bytes, &view);
    if (result != DAK_ANTHEM_BUS_OK) {
        return result;
    }
    do {
        sent = send(socket_fd, packet, packet_bytes, MSG_NOSIGNAL);
    } while (sent < 0 && errno == EINTR);
    if (sent < 0) {
        return DAK_ANTHEM_BUS_IO_ERROR;
    }
    if ((size_t)sent != packet_bytes) {
        return DAK_ANTHEM_BUS_IO_ERROR;
    }
    return DAK_ANTHEM_BUS_OK;
}

dak_anthem_bus_result dak_anthem_bus_receive_packet(
    int socket_fd,
    uint8_t *buffer,
    size_t buffer_capacity,
    size_t *received_bytes)
{
    struct iovec vector;
    struct msghdr message;
    dak_anthem_bus_frame_view view;
    dak_anthem_bus_result result;
    ssize_t received;

    if (socket_fd < 0 || buffer == NULL || received_bytes == NULL ||
        buffer_capacity < DAK_ANTHEM_BUS_HEADER_SIZE) {
        return DAK_ANTHEM_BUS_INVALID_ARGUMENT;
    }
    *received_bytes = 0u;
    memset(&message, 0, sizeof(message));
    vector.iov_base = buffer;
    vector.iov_len = buffer_capacity;
    message.msg_iov = &vector;
    message.msg_iovlen = 1u;

    do {
        received = recvmsg(socket_fd, &message, MSG_TRUNC);
    } while (received < 0 && errno == EINTR);
    if (received == 0) {
        return DAK_ANTHEM_BUS_PEER_CLOSED;
    }
    if (received < 0) {
        return DAK_ANTHEM_BUS_IO_ERROR;
    }
    if ((message.msg_flags & MSG_TRUNC) != 0 || (size_t)received > buffer_capacity) {
        return DAK_ANTHEM_BUS_BUFFER_TOO_SMALL;
    }
    result = dak_anthem_bus_decode_packet(buffer, (size_t)received, &view);
    if (result != DAK_ANTHEM_BUS_OK) {
        return result;
    }
    *received_bytes = (size_t)received;
    return DAK_ANTHEM_BUS_OK;
}
#endif
