#ifndef PYTYLIKI_SILICON_ATOMIC_H
#define PYTYLIKI_SILICON_ATOMIC_H

#include "portable_atomic.h"

typedef pl_atomic_u32 pl_silicon_atomic_uint;

static inline void pl_silicon_atomic_init(pl_silicon_atomic_uint *object,
                                          uint32_t value) {
    pl_atomic_u32_init(object, value);
}
static inline uint32_t pl_silicon_atomic_load_relaxed(
    const pl_silicon_atomic_uint *object) {
    return pl_atomic_u32_load(object, PL_ATOMIC_ORDER_RELAXED);
}
static inline uint32_t pl_silicon_atomic_load_acquire(
    const pl_silicon_atomic_uint *object) {
    return pl_atomic_u32_load(object, PL_ATOMIC_ORDER_ACQUIRE);
}
static inline uint32_t pl_silicon_atomic_load(
    const pl_silicon_atomic_uint *object) {
    return pl_atomic_u32_load(object, PL_ATOMIC_ORDER_SEQ_CST);
}
static inline uint32_t pl_silicon_atomic_fetch_add_relaxed(
    pl_silicon_atomic_uint *object, uint32_t value) {
    return pl_atomic_u32_fetch_add(object, value, PL_ATOMIC_ORDER_RELAXED);
}
static inline void pl_silicon_atomic_store_release(
    pl_silicon_atomic_uint *object, uint32_t value) {
    pl_atomic_u32_store(object, value, PL_ATOMIC_ORDER_RELEASE);
}


static inline int pl_silicon_atomic_is_lock_free(
    const pl_silicon_atomic_uint *object) {
    if (object == NULL) return 0;
#if defined(_MSC_VER) && !defined(__clang__)
    /* Aligned 32-bit Win32 Interlocked operations are hardware lock-free. */
    return (((uintptr_t)object % (uintptr_t)sizeof(long)) == 0u);
#else
    return atomic_is_lock_free(object);
#endif
}

#endif
