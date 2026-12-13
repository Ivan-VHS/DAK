#include <dak/ring.h>

#include <string.h>

static int dak_ring_valid_capacity(size_t capacity)
{
    return capacity >= 2u && capacity <= (size_t)UINT32_MAX / 2u &&
           (capacity & (capacity - 1u)) == 0u;
}

dak_status_t dak_ring_init(dak_ring_t *ring, dak_ring_slot_t *slots,
                           size_t capacity, size_t item_size)
{
    if (ring == NULL || slots == NULL) {
        return DAK_ERR_NULL;
    }
    if (!dak_ring_valid_capacity(capacity) || item_size == 0u ||
        item_size > DAK_RING_MAX_ITEM_BYTES) {
        return DAK_ERR_INVALID;
    }
    ring->slots = slots;
    ring->capacity = capacity;
    ring->item_size = item_size;
    atomic_init(&ring->head, 0u);
    atomic_init(&ring->tail, 0u);
    (void)memset(slots, 0, capacity * sizeof(*slots));
    return DAK_OK;
}

dak_status_t dak_ring_push(dak_ring_t *ring, const void *item)
{
    uint_fast32_t head;
    uint_fast32_t tail;
    size_t index;

    if (ring == NULL || item == NULL || ring->slots == NULL) {
        return DAK_ERR_NULL;
    }
    head = atomic_load_explicit(&ring->head, memory_order_relaxed);
    tail = atomic_load_explicit(&ring->tail, memory_order_acquire);
    if ((uint_fast32_t)(head - tail) >= (uint_fast32_t)ring->capacity) {
        return DAK_ERR_FULL;
    }
    index = (size_t)(head % (uint_fast32_t)ring->capacity);
    (void)memcpy(ring->slots[index].bytes, item, ring->item_size);
    atomic_store_explicit(&ring->head, head + 1u, memory_order_release);
    return DAK_OK;
}

dak_status_t dak_ring_pop(dak_ring_t *ring, void *out_item)
{
    uint_fast32_t head;
    uint_fast32_t tail;
    size_t index;

    if (ring == NULL || out_item == NULL || ring->slots == NULL) {
        return DAK_ERR_NULL;
    }
    tail = atomic_load_explicit(&ring->tail, memory_order_relaxed);
    head = atomic_load_explicit(&ring->head, memory_order_acquire);
    if (tail == head) {
        return DAK_ERR_EMPTY;
    }
    index = (size_t)(tail % (uint_fast32_t)ring->capacity);
    (void)memcpy(out_item, ring->slots[index].bytes, ring->item_size);
    atomic_store_explicit(&ring->tail, tail + 1u, memory_order_release);
    return DAK_OK;
}

size_t dak_ring_count(const dak_ring_t *ring)
{
    uint_fast32_t head;
    uint_fast32_t tail;
    uint_fast32_t count;

    if (ring == NULL || ring->slots == NULL) {
        return 0u;
    }
    head = atomic_load_explicit(&ring->head, memory_order_acquire);
    tail = atomic_load_explicit(&ring->tail, memory_order_acquire);
    count = head - tail;
    return count > (uint_fast32_t)ring->capacity ? ring->capacity : (size_t)count;
}

size_t dak_ring_space(const dak_ring_t *ring)
{
    return ring == NULL ? 0u : ring->capacity - dak_ring_count(ring);
}
