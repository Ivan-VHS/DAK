#ifndef DAK_KERNEL_IPC_RING_H
#define DAK_KERNEL_IPC_RING_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_KERNEL_IPC_RING_MAX_CAPACITY 64u
#define DAK_KERNEL_IPC_MAX_PAYLOAD 256u

typedef struct dak_kernel_ipc_message {
    uint64_t sender_id;
    uint64_t receiver_id;
    uint64_t sequence;
    uint32_t kind;
    uint32_t payload_size;
    uint8_t payload[DAK_KERNEL_IPC_MAX_PAYLOAD];
} dak_kernel_ipc_message;

typedef enum dak_kernel_ipc_status {
    DAK_KERNEL_IPC_OK = 0,
    DAK_KERNEL_IPC_EMPTY,
    DAK_KERNEL_IPC_FULL,
    DAK_KERNEL_IPC_INVALID
} dak_kernel_ipc_status;

/*
 * Single-producer/single-consumer queue.
 *
 * Capacity must be a power of two in [2, 64]. The producer owns enqueue_index
 * and the consumer owns dequeue_index. The release/acquire pairs publish slot
 * contents without a mutex. Multiple producers or consumers require external
 * serialization and are deliberately outside this ABI.
 *
 * This primitive transports bytes only. Reaper admission and DAK's capability
 * ledger must authorize endpoints and message kinds before send/receive.
 */
typedef struct dak_kernel_ipc_ring {
    _Atomic uint32_t enqueue_index;
    _Atomic uint32_t dequeue_index;
    uint32_t capacity;
    dak_kernel_ipc_message slots[DAK_KERNEL_IPC_RING_MAX_CAPACITY];
} dak_kernel_ipc_ring;

dak_kernel_ipc_status dak_kernel_ipc_ring_init(
    dak_kernel_ipc_ring *ring,
    uint32_t capacity
);

dak_kernel_ipc_status dak_kernel_ipc_ring_push(
    dak_kernel_ipc_ring *ring,
    const dak_kernel_ipc_message *message
);

dak_kernel_ipc_status dak_kernel_ipc_ring_pop(
    dak_kernel_ipc_ring *ring,
    dak_kernel_ipc_message *message
);

uint32_t dak_kernel_ipc_ring_count(const dak_kernel_ipc_ring *ring);

#ifdef __cplusplus
}
#endif

#endif
