#ifndef DAK_MOBILE_RING_H
#define DAK_MOBILE_RING_H

#include <dak/status.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_RING_MAX_ITEM_BYTES 256u

typedef struct dak_ring_slot {
    unsigned char bytes[DAK_RING_MAX_ITEM_BYTES];
} dak_ring_slot_t;

/* Single-producer/single-consumer bounded queue; storage is caller-provided. */
typedef struct dak_ring {
    dak_ring_slot_t *slots;
    size_t capacity;
    size_t item_size;
    atomic_uint_fast32_t head;
    atomic_uint_fast32_t tail;
} dak_ring_t;

dak_status_t dak_ring_init(dak_ring_t *ring, dak_ring_slot_t *slots,
                           size_t capacity, size_t item_size);
dak_status_t dak_ring_push(dak_ring_t *ring, const void *item);
dak_status_t dak_ring_pop(dak_ring_t *ring, void *out_item);
size_t dak_ring_count(const dak_ring_t *ring);
size_t dak_ring_space(const dak_ring_t *ring);

#ifdef __cplusplus
}
#endif
#endif
