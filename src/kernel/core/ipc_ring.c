#include "ipc_ring.h"

static int is_power_of_two(uint32_t value) {
    return value >= 2u && value <= DAK_KERNEL_IPC_RING_MAX_CAPACITY &&
        (value & (value - 1u)) == 0u;
}

static int message_valid(const dak_kernel_ipc_message *message) {
    return message != NULL &&
        message->sender_id != 0u &&
        message->receiver_id != 0u &&
        message->sender_id != message->receiver_id &&
        message->sequence != 0u &&
        message->kind != 0u &&
        message->payload_size <= DAK_KERNEL_IPC_MAX_PAYLOAD;
}

static int ring_valid(const dak_kernel_ipc_ring *ring) {
    return ring != NULL && is_power_of_two(ring->capacity);
}

static void message_clear(dak_kernel_ipc_message *message) {
    message->sender_id = 0u;
    message->receiver_id = 0u;
    message->sequence = 0u;
    message->kind = 0u;
    message->payload_size = 0u;
    for (uint32_t index = 0u; index < DAK_KERNEL_IPC_MAX_PAYLOAD; ++index) {
        message->payload[index] = 0u;
    }
}

dak_kernel_ipc_status dak_kernel_ipc_ring_init(
    dak_kernel_ipc_ring *ring,
    uint32_t capacity
) {
    if (ring == NULL || !is_power_of_two(capacity)) {
        return DAK_KERNEL_IPC_INVALID;
    }

    atomic_init(&ring->enqueue_index, 0u);
    atomic_init(&ring->dequeue_index, 0u);
    ring->capacity = capacity;
    for (uint32_t index = 0u; index < DAK_KERNEL_IPC_RING_MAX_CAPACITY; ++index) {
        message_clear(&ring->slots[index]);
    }
    return DAK_KERNEL_IPC_OK;
}

dak_kernel_ipc_status dak_kernel_ipc_ring_push(
    dak_kernel_ipc_ring *ring,
    const dak_kernel_ipc_message *message
) {
    if (!ring_valid(ring) || !message_valid(message)) {
        return DAK_KERNEL_IPC_INVALID;
    }

    const uint32_t head = atomic_load_explicit(
        &ring->enqueue_index, memory_order_relaxed
    );
    const uint32_t tail = atomic_load_explicit(
        &ring->dequeue_index, memory_order_acquire
    );
    if ((uint32_t)(head - tail) >= ring->capacity) {
        return DAK_KERNEL_IPC_FULL;
    }

    dak_kernel_ipc_message *slot = &ring->slots[head & (ring->capacity - 1u)];
    slot->sender_id = message->sender_id;
    slot->receiver_id = message->receiver_id;
    slot->sequence = message->sequence;
    slot->kind = message->kind;
    slot->payload_size = message->payload_size;
    for (uint32_t index = 0u; index < message->payload_size; ++index) {
        slot->payload[index] = message->payload[index];
    }
    for (uint32_t index = message->payload_size;
         index < DAK_KERNEL_IPC_MAX_PAYLOAD; ++index) {
        slot->payload[index] = 0u;
    }

    atomic_store_explicit(
        &ring->enqueue_index, head + 1u, memory_order_release
    );
    return DAK_KERNEL_IPC_OK;
}

dak_kernel_ipc_status dak_kernel_ipc_ring_pop(
    dak_kernel_ipc_ring *ring,
    dak_kernel_ipc_message *message
) {
    if (!ring_valid(ring) || message == NULL) {
        return DAK_KERNEL_IPC_INVALID;
    }

    const uint32_t tail = atomic_load_explicit(
        &ring->dequeue_index, memory_order_relaxed
    );
    const uint32_t head = atomic_load_explicit(
        &ring->enqueue_index, memory_order_acquire
    );
    if (head == tail) {
        return DAK_KERNEL_IPC_EMPTY;
    }

    dak_kernel_ipc_message *slot = &ring->slots[tail & (ring->capacity - 1u)];
    if (!message_valid(slot)) {
        return DAK_KERNEL_IPC_INVALID;
    }
    message->sender_id = slot->sender_id;
    message->receiver_id = slot->receiver_id;
    message->sequence = slot->sequence;
    message->kind = slot->kind;
    message->payload_size = slot->payload_size;
    for (uint32_t index = 0u; index < slot->payload_size; ++index) {
        message->payload[index] = slot->payload[index];
    }
    for (uint32_t index = slot->payload_size;
         index < DAK_KERNEL_IPC_MAX_PAYLOAD; ++index) {
        message->payload[index] = 0u;
    }

    message_clear(slot);
    atomic_store_explicit(
        &ring->dequeue_index, tail + 1u, memory_order_release
    );
    return DAK_KERNEL_IPC_OK;
}

uint32_t dak_kernel_ipc_ring_count(const dak_kernel_ipc_ring *ring) {
    if (!ring_valid(ring)) {
        return 0u;
    }

    const uint32_t head = atomic_load_explicit(
        &ring->enqueue_index, memory_order_acquire
    );
    const uint32_t tail = atomic_load_explicit(
        &ring->dequeue_index, memory_order_acquire
    );
    const uint32_t count = (uint32_t)(head - tail);
    /* A concurrent dequeue can make this non-atomic snapshot look inverted. */
    return count > ring->capacity ? 0u : count;
}
