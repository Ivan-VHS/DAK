#ifndef DAK_GAME_NETWORK_H
#define DAK_GAME_NETWORK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_NETWORK_ABI_VERSION 1u
#define DAK_GAME_NETWORK_MAX_PEERS 32u
#define DAK_GAME_NETWORK_MAX_WINDOW 128u
#define DAK_GAME_NETWORK_MAX_INPUT_BYTES 64u

typedef enum {
    DAK_GAME_NETWORK_OK = 0,
    DAK_GAME_NETWORK_INVALID_ARGUMENT = 1,
    DAK_GAME_NETWORK_CAPACITY_EXCEEDED = 2,
    DAK_GAME_NETWORK_STALE_PEER = 3,
    DAK_GAME_NETWORK_DUPLICATE_PEER = 4,
    DAK_GAME_NETWORK_WINDOW_EXCEEDED = 5,
    DAK_GAME_NETWORK_SEQUENCE_ERROR = 6,
    DAK_GAME_NETWORK_TICK_REGRESSION = 7,
    DAK_GAME_NETWORK_NOT_READY = 8,
    DAK_GAME_NETWORK_BUFFER_TOO_SMALL = 9,
    DAK_GAME_NETWORK_DUPLICATE_INPUT = 10,
    DAK_GAME_NETWORK_BACKPRESSURE = 11,
    DAK_GAME_NETWORK_CHECKSUM_MISMATCH = 12
} DakGameNetworkStatus;

typedef struct {
    uint32_t index;
    uint32_t generation;
} DakGameNetworkPeerHandle;

typedef struct {
    uint64_t peer_id;
    uint64_t last_sequence;
    uint64_t last_tick;
    uint32_t generation;
    uint32_t active;
    uint32_t retired;
    uint32_t tick_initialized;
} DakGameNetworkPeerSlot;

typedef struct {
    uint64_t peer_id;
    uint64_t tick;
    uint64_t sequence;
    uint32_t payload_size;
    uint32_t active;
    uint8_t payload[DAK_GAME_NETWORK_MAX_INPUT_BYTES];
} DakGameNetworkInputSlot;

typedef struct {
    uint64_t peer_id;
    uint64_t tick;
    uint64_t sequence;
    uint32_t payload_size;
    uint8_t payload[DAK_GAME_NETWORK_MAX_INPUT_BYTES];
} DakGameNetworkInput;

typedef struct {
    DakGameNetworkPeerSlot *peers;
    DakGameNetworkInputSlot *inputs;
    uint32_t peer_capacity;
    uint32_t active_peer_count;
    uint32_t window_ticks;
    uint32_t initialized;
    uint64_t current_tick;
} DakGameNetworkSession;

DakGameNetworkStatus dak_game_network_init(
    DakGameNetworkSession *session,
    DakGameNetworkPeerSlot *peers,
    uint32_t peer_capacity,
    DakGameNetworkInputSlot *input_slots,
    size_t input_slot_count,
    uint32_t window_ticks
);
DakGameNetworkStatus dak_game_network_peer_add(
    DakGameNetworkSession *session,
    uint64_t peer_id,
    DakGameNetworkPeerHandle *handle_out
);
DakGameNetworkStatus dak_game_network_peer_remove(
    DakGameNetworkSession *session,
    DakGameNetworkPeerHandle peer
);
DakGameNetworkStatus dak_game_network_set_current_tick(
    DakGameNetworkSession *session,
    uint64_t current_tick
);
/* Reliable, ordered provider ingress: sequence must be exactly previous+1. */
DakGameNetworkStatus dak_game_network_receive_input(
    DakGameNetworkSession *session,
    DakGameNetworkPeerHandle peer,
    uint64_t tick,
    uint64_t sequence,
    const uint8_t *payload,
    uint32_t payload_size
);
/*
 * Collects exactly one input from every active peer for tick. Outputs in
 * ascending peer_id order. No output is written until readiness and capacity
 * have both been established; collected slots are then consumed.
 */
DakGameNetworkStatus dak_game_network_collect_tick(
    DakGameNetworkSession *session,
    uint64_t tick,
    DakGameNetworkInput *outputs,
    size_t output_capacity,
    size_t *required_count_out
);

typedef struct {
    uint64_t tick;
    uint64_t checksum;
    uint32_t size;
    uint32_t active;
} DakGameRollbackFrame;

typedef struct {
    DakGameRollbackFrame *frames;
    uint8_t *storage;
    size_t frame_capacity;
    size_t frame_stride;
    uint32_t initialized;
    uint32_t reserved;
} DakGameRollbackStore;

DakGameNetworkStatus dak_game_rollback_init(
    DakGameRollbackStore *store,
    DakGameRollbackFrame *frames,
    size_t frame_capacity,
    uint8_t *storage,
    size_t storage_bytes,
    size_t frame_stride
);
DakGameNetworkStatus dak_game_rollback_capture(
    DakGameRollbackStore *store,
    uint64_t tick,
    const uint8_t *state,
    size_t state_size
);
DakGameNetworkStatus dak_game_rollback_restore(
    const DakGameRollbackStore *store,
    uint64_t tick,
    uint8_t *state_out,
    size_t state_capacity,
    size_t *required_size_out
);

const char *dak_game_network_status_name(DakGameNetworkStatus status);

#ifdef __cplusplus
}
#endif

#endif
