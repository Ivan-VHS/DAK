#include "ipc_ring.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_kernel_ipc_message make_message(
    uint64_t sequence,
    const uint8_t *payload,
    uint32_t payload_size
) {
    dak_kernel_ipc_message message;
    message.sender_id = 11u;
    message.receiver_id = 22u;
    message.sequence = sequence;
    message.kind = 7u;
    message.payload_size = payload_size;
    for (uint32_t index = 0u; index < DAK_KERNEL_IPC_MAX_PAYLOAD; ++index) {
        if (index < payload_size) {
            message.payload[index] = payload[index];
        } else {
            message.payload[index] = 0u;
        }
    }
    return message;
}

static int test_init_and_invalid_messages(void) {
    dak_kernel_ipc_ring ring;
    dak_kernel_ipc_message message = make_message(1u, NULL, 0u);

    CHECK(dak_kernel_ipc_ring_init(NULL, 2u) == DAK_KERNEL_IPC_INVALID);
    CHECK(dak_kernel_ipc_ring_init(&ring, 0u) == DAK_KERNEL_IPC_INVALID);
    CHECK(dak_kernel_ipc_ring_init(&ring, 3u) == DAK_KERNEL_IPC_INVALID);
    CHECK(dak_kernel_ipc_ring_init(&ring, 128u) == DAK_KERNEL_IPC_INVALID);
    CHECK(dak_kernel_ipc_ring_init(&ring, 8u) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_count(&ring) == 0u);
    CHECK(dak_kernel_ipc_ring_push(&ring, NULL) == DAK_KERNEL_IPC_INVALID);

    message.sender_id = 0u;
    CHECK(dak_kernel_ipc_ring_push(&ring, &message) == DAK_KERNEL_IPC_INVALID);
    message.sender_id = 11u;
    message.receiver_id = 11u;
    CHECK(dak_kernel_ipc_ring_push(&ring, &message) == DAK_KERNEL_IPC_INVALID);
    message.receiver_id = 22u;
    message.sequence = 0u;
    CHECK(dak_kernel_ipc_ring_push(&ring, &message) == DAK_KERNEL_IPC_INVALID);
    message.sequence = 1u;
    message.kind = 0u;
    CHECK(dak_kernel_ipc_ring_push(&ring, &message) == DAK_KERNEL_IPC_INVALID);
    message.kind = 7u;
    message.payload_size = DAK_KERNEL_IPC_MAX_PAYLOAD + 1u;
    CHECK(dak_kernel_ipc_ring_push(&ring, &message) == DAK_KERNEL_IPC_INVALID);
    CHECK(dak_kernel_ipc_ring_pop(&ring, NULL) == DAK_KERNEL_IPC_INVALID);
    return 1;
}

static int test_fifo_capacity_and_payload(void) {
    dak_kernel_ipc_ring ring;
    dak_kernel_ipc_message output;
    uint8_t payload[DAK_KERNEL_IPC_MAX_PAYLOAD];
    for (uint32_t index = 0u; index < DAK_KERNEL_IPC_MAX_PAYLOAD; ++index) {
        payload[index] = (uint8_t)(index & 0xffu);
    }

    CHECK(dak_kernel_ipc_ring_init(&ring, 4u) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_EMPTY);

    dak_kernel_ipc_message first = make_message(1u, payload, 3u);
    dak_kernel_ipc_message second = make_message(2u, payload, 0u);
    dak_kernel_ipc_message third = make_message(3u, payload, DAK_KERNEL_IPC_MAX_PAYLOAD);
    dak_kernel_ipc_message fourth = make_message(4u, payload, 7u);
    dak_kernel_ipc_message fifth = make_message(5u, payload, 1u);

    CHECK(dak_kernel_ipc_ring_push(&ring, &first) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_push(&ring, &second) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_push(&ring, &third) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_push(&ring, &fourth) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_count(&ring) == 4u);
    CHECK(dak_kernel_ipc_ring_push(&ring, &fifth) == DAK_KERNEL_IPC_FULL);

    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
    CHECK(output.sequence == 1u && output.payload_size == 3u);
    CHECK(memcmp(output.payload, payload, 3u) == 0);
    for (uint32_t index = 3u; index < DAK_KERNEL_IPC_MAX_PAYLOAD; ++index) {
        CHECK(output.payload[index] == 0u);
    }
    CHECK(dak_kernel_ipc_ring_count(&ring) == 3u);
    CHECK(dak_kernel_ipc_ring_push(&ring, &fifth) == DAK_KERNEL_IPC_OK);

    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
    CHECK(output.sequence == 2u && output.payload_size == 0u);
    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
    CHECK(output.sequence == 3u && output.payload_size == DAK_KERNEL_IPC_MAX_PAYLOAD);
    CHECK(memcmp(output.payload, payload, DAK_KERNEL_IPC_MAX_PAYLOAD) == 0);
    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
    CHECK(output.sequence == 4u);
    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
    CHECK(output.sequence == 5u);
    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_EMPTY);
    CHECK(dak_kernel_ipc_ring_count(&ring) == 0u);
    return 1;
}

static int test_index_wrap_and_full_ring(void) {
    dak_kernel_ipc_ring ring;
    dak_kernel_ipc_message output;
    CHECK(dak_kernel_ipc_ring_init(&ring, 2u) == DAK_KERNEL_IPC_OK);

    for (uint64_t sequence = 1u; sequence <= 1000u; ++sequence) {
        dak_kernel_ipc_message input = make_message(sequence, NULL, 0u);
        CHECK(dak_kernel_ipc_ring_push(&ring, &input) == DAK_KERNEL_IPC_OK);
        CHECK(dak_kernel_ipc_ring_count(&ring) == 1u);
        CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
        CHECK(output.sequence == sequence);
    }

    /*
     * Exercise uint32_t counter rollover, not just the slot-mask rollover
     * covered by the 1000-iteration loop above.
     */
    atomic_store_explicit(&ring.enqueue_index, UINT32_MAX - 1u, memory_order_relaxed);
    atomic_store_explicit(&ring.dequeue_index, UINT32_MAX - 1u, memory_order_relaxed);

    dak_kernel_ipc_message first = make_message(1001u, NULL, 0u);
    dak_kernel_ipc_message second = make_message(1002u, NULL, 0u);
    CHECK(dak_kernel_ipc_ring_push(&ring, &first) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_push(&ring, &second) == DAK_KERNEL_IPC_OK);
    CHECK(dak_kernel_ipc_ring_push(&ring, &second) == DAK_KERNEL_IPC_FULL);
    CHECK(dak_kernel_ipc_ring_count(&ring) == 2u);
    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
    CHECK(output.sequence == 1001u);
    CHECK(dak_kernel_ipc_ring_pop(&ring, &output) == DAK_KERNEL_IPC_OK);
    CHECK(output.sequence == 1002u);
    CHECK(dak_kernel_ipc_ring_count(&ring) == 0u);
    return 1;
}

static int test_deterministic_model_stress(void) {
    enum { CAPACITY = 16, ITERATIONS = 50000 };
    dak_kernel_ipc_ring ring;
    dak_kernel_ipc_message reference[CAPACITY];
    uint32_t reference_head = 0u;
    uint32_t reference_count = 0u;
    uint32_t random = UINT32_C(0x51a7c0de);
    uint64_t sequence = 0u;

    CHECK(dak_kernel_ipc_ring_init(&ring, CAPACITY) == DAK_KERNEL_IPC_OK);
    memset(reference, 0, sizeof reference);

    for (uint32_t step = 0u; step < ITERATIONS; ++step) {
        dak_kernel_ipc_message observed;
        random = random * UINT32_C(1664525) + UINT32_C(1013904223);

        if ((random & 1u) != 0u) {
            if (reference_count == CAPACITY) {
                dak_kernel_ipc_message overflow = make_message(++sequence, NULL, 0u);
                CHECK(dak_kernel_ipc_ring_push(&ring, &overflow) == DAK_KERNEL_IPC_FULL);
            } else {
                uint8_t payload[DAK_KERNEL_IPC_MAX_PAYLOAD];
                uint32_t payload_size = (uint32_t)(sequence % (DAK_KERNEL_IPC_MAX_PAYLOAD + 1u));
                for (uint32_t index = 0u; index < DAK_KERNEL_IPC_MAX_PAYLOAD; ++index) {
                    payload[index] = (uint8_t)((sequence + (uint64_t)index * 17u) & 0xffu);
                }
                dak_kernel_ipc_message input = make_message(++sequence, payload, payload_size);
                uint32_t tail = (reference_head + reference_count) % CAPACITY;
                CHECK(dak_kernel_ipc_ring_push(&ring, &input) == DAK_KERNEL_IPC_OK);
                reference[tail] = input;
                ++reference_count;
            }
        } else if (reference_count == 0u) {
            CHECK(dak_kernel_ipc_ring_pop(&ring, &observed) == DAK_KERNEL_IPC_EMPTY);
        } else {
            const dak_kernel_ipc_message *expected = &reference[reference_head];
            CHECK(dak_kernel_ipc_ring_pop(&ring, &observed) == DAK_KERNEL_IPC_OK);
            CHECK(observed.sender_id == expected->sender_id);
            CHECK(observed.receiver_id == expected->receiver_id);
            CHECK(observed.sequence == expected->sequence);
            CHECK(observed.kind == expected->kind);
            CHECK(observed.payload_size == expected->payload_size);
            CHECK(memcmp(observed.payload, expected->payload, DAK_KERNEL_IPC_MAX_PAYLOAD) == 0);
            reference_head = (reference_head + 1u) % CAPACITY;
            --reference_count;
        }

        CHECK(dak_kernel_ipc_ring_count(&ring) == reference_count);
    }

    while (reference_count > 0u) {
        dak_kernel_ipc_message observed;
        const dak_kernel_ipc_message *expected = &reference[reference_head];
        CHECK(dak_kernel_ipc_ring_pop(&ring, &observed) == DAK_KERNEL_IPC_OK);
        CHECK(observed.sequence == expected->sequence);
        CHECK(observed.payload_size == expected->payload_size);
        CHECK(memcmp(observed.payload, expected->payload, DAK_KERNEL_IPC_MAX_PAYLOAD) == 0);
        reference_head = (reference_head + 1u) % CAPACITY;
        --reference_count;
    }
    CHECK(dak_kernel_ipc_ring_pop(&ring, &(dak_kernel_ipc_message){0}) == DAK_KERNEL_IPC_EMPTY);
    return 1;
}

int main(void) {
    if (!test_init_and_invalid_messages() ||
        !test_fifo_capacity_and_payload() ||
        !test_index_wrap_and_full_ring() ||
        !test_deterministic_model_stress()) {
        return 1;
    }
    puts("DAK kernel IPC ring tests passed");
    return 0;
}
