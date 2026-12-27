#ifndef PYTYLIKI_PORTABLE_ATOMIC_H
#define PYTYLIKI_PORTABLE_ATOMIC_H

#include <stddef.h>
#include <stdint.h>

/* A small atomic portability boundary shared by the public C ABI and runtimes. */
typedef enum pl_atomic_memory_order {
    PL_ATOMIC_ORDER_RELAXED = 0,
    PL_ATOMIC_ORDER_CONSUME,
    PL_ATOMIC_ORDER_ACQUIRE,
    PL_ATOMIC_ORDER_RELEASE,
    PL_ATOMIC_ORDER_ACQ_REL,
    PL_ATOMIC_ORDER_SEQ_CST
} pl_atomic_memory_order;

#if defined(_MSC_VER) && !defined(__clang__)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <intrin.h>

typedef volatile long long pl_atomic_u64;
typedef volatile long pl_atomic_u32;
#if defined(_WIN64)
typedef volatile long long pl_atomic_size;
#else
typedef volatile long pl_atomic_size;
#endif

static inline void pl_atomic_u64_init(pl_atomic_u64 *value, uint64_t initial) {
    (void)_InterlockedExchange64(value, (long long)initial);
}
static inline uint64_t pl_atomic_u64_load(const pl_atomic_u64 *value,
                                          pl_atomic_memory_order order) {
    (void)order;
    return (uint64_t)_InterlockedCompareExchange64(
        (volatile long long *)value, 0, 0);
}
static inline void pl_atomic_u64_store(pl_atomic_u64 *value, uint64_t desired,
                                       pl_atomic_memory_order order) {
    (void)order;
    (void)_InterlockedExchange64(value, (long long)desired);
}
static inline uint64_t pl_atomic_u64_fetch_add(pl_atomic_u64 *value,
                                               uint64_t amount,
                                               pl_atomic_memory_order order) {
    (void)order;
    return (uint64_t)_InterlockedExchangeAdd64(value, (long long)amount);
}
static inline int pl_atomic_u64_compare_exchange(
    pl_atomic_u64 *value, uint64_t *expected, uint64_t desired,
    pl_atomic_memory_order success_order, pl_atomic_memory_order failure_order) {
    long long observed;
    (void)success_order;
    (void)failure_order;
    observed = _InterlockedCompareExchange64(
        value, (long long)desired, (long long)*expected);
    if ((uint64_t)observed == *expected) return 1;
    *expected = (uint64_t)observed;
    return 0;
}

static inline void pl_atomic_u32_init(pl_atomic_u32 *value, uint32_t initial) {
    (void)_InterlockedExchange(value, (long)initial);
}
static inline uint32_t pl_atomic_u32_load(const pl_atomic_u32 *value,
                                          pl_atomic_memory_order order) {
    (void)order;
    return (uint32_t)_InterlockedCompareExchange(
        (volatile long *)value, 0, 0);
}
static inline uint32_t pl_atomic_u32_fetch_add(pl_atomic_u32 *value,
                                               uint32_t amount,
                                               pl_atomic_memory_order order) {
    (void)order;
    return (uint32_t)_InterlockedExchangeAdd(value, (long)amount);
}
static inline void pl_atomic_u32_store(pl_atomic_u32 *value, uint32_t desired,
                                       pl_atomic_memory_order order) {
    (void)order;
    (void)_InterlockedExchange(value, (long)desired);
}

static inline int pl_atomic_u32_is_lock_free(const pl_atomic_u32 *value) {
    (void)value;
    /* MSVC Interlocked 32-bit operations are hardware-backed and lock-free. */
    return 1;
}

static inline void pl_atomic_size_init(pl_atomic_size *value, size_t initial) {
#if defined(_WIN64)
    (void)_InterlockedExchange64(value, (long long)initial);
#else
    (void)_InterlockedExchange(value, (long)initial);
#endif
}
static inline size_t pl_atomic_size_load(const pl_atomic_size *value,
                                         pl_atomic_memory_order order) {
    (void)order;
#if defined(_WIN64)
    return (size_t)_InterlockedCompareExchange64(
        (volatile long long *)value, 0, 0);
#else
    return (size_t)_InterlockedCompareExchange(
        (volatile long *)value, 0, 0);
#endif
}
static inline void pl_atomic_size_store(pl_atomic_size *value, size_t desired,
                                        pl_atomic_memory_order order) {
    (void)order;
#if defined(_WIN64)
    (void)_InterlockedExchange64(value, (long long)desired);
#else
    (void)_InterlockedExchange(value, (long)desired);
#endif
}
static inline void pl_atomic_thread_fence(pl_atomic_memory_order order) {
    (void)order;
    MemoryBarrier();
}

#else
#include <stdatomic.h>

typedef atomic_uint_least64_t pl_atomic_u64;
typedef atomic_uint_least32_t pl_atomic_u32;
typedef atomic_size_t pl_atomic_size;

static inline memory_order pl_atomic_native_order(pl_atomic_memory_order order) {
    switch (order) {
    case PL_ATOMIC_ORDER_RELAXED: return memory_order_relaxed;
    case PL_ATOMIC_ORDER_CONSUME: return memory_order_consume;
    case PL_ATOMIC_ORDER_ACQUIRE: return memory_order_acquire;
    case PL_ATOMIC_ORDER_RELEASE: return memory_order_release;
    case PL_ATOMIC_ORDER_ACQ_REL: return memory_order_acq_rel;
    case PL_ATOMIC_ORDER_SEQ_CST: default: return memory_order_seq_cst;
    }
}
static inline void pl_atomic_u64_init(pl_atomic_u64 *value, uint64_t initial) {
    atomic_init(value, initial);
}
static inline uint64_t pl_atomic_u64_load(const pl_atomic_u64 *value,
                                          pl_atomic_memory_order order) {
    return atomic_load_explicit(value, pl_atomic_native_order(order));
}
static inline void pl_atomic_u64_store(pl_atomic_u64 *value, uint64_t desired,
                                       pl_atomic_memory_order order) {
    atomic_store_explicit(value, desired, pl_atomic_native_order(order));
}
static inline uint64_t pl_atomic_u64_fetch_add(pl_atomic_u64 *value,
                                               uint64_t amount,
                                               pl_atomic_memory_order order) {
    return atomic_fetch_add_explicit(value, amount, pl_atomic_native_order(order));
}
static inline int pl_atomic_u64_compare_exchange(
    pl_atomic_u64 *value, uint64_t *expected, uint64_t desired,
    pl_atomic_memory_order success_order, pl_atomic_memory_order failure_order) {
    return atomic_compare_exchange_strong_explicit(
        value, expected, desired, pl_atomic_native_order(success_order),
        pl_atomic_native_order(failure_order));
}
static inline void pl_atomic_u32_init(pl_atomic_u32 *value, uint32_t initial) {
    atomic_init(value, initial);
}
static inline uint32_t pl_atomic_u32_load(const pl_atomic_u32 *value,
                                          pl_atomic_memory_order order) {
    return atomic_load_explicit(value, pl_atomic_native_order(order));
}
static inline uint32_t pl_atomic_u32_fetch_add(pl_atomic_u32 *value,
                                               uint32_t amount,
                                               pl_atomic_memory_order order) {
    return atomic_fetch_add_explicit(value, amount, pl_atomic_native_order(order));
}
static inline void pl_atomic_u32_store(pl_atomic_u32 *value, uint32_t desired,
                                       pl_atomic_memory_order order) {
    atomic_store_explicit(value, desired, pl_atomic_native_order(order));
}

static inline int pl_atomic_u32_is_lock_free(const pl_atomic_u32 *value) {
    return atomic_is_lock_free(value);
}
static inline void pl_atomic_size_init(pl_atomic_size *value, size_t initial) {
    atomic_init(value, initial);
}
static inline size_t pl_atomic_size_load(const pl_atomic_size *value,
                                         pl_atomic_memory_order order) {
    return atomic_load_explicit(value, pl_atomic_native_order(order));
}
static inline void pl_atomic_size_store(pl_atomic_size *value, size_t desired,
                                        pl_atomic_memory_order order) {
    atomic_store_explicit(value, desired, pl_atomic_native_order(order));
}
static inline void pl_atomic_thread_fence(pl_atomic_memory_order order) {
    atomic_thread_fence(pl_atomic_native_order(order));
}
#endif

#endif
