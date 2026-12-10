#ifndef DAK_REAPER_EXECUTION_FABRIC_H
#define DAK_REAPER_EXECUTION_FABRIC_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
#include <atomic>
typedef std::atomic_uint_fast64_t DakFabricAtomicWord;
typedef std::atomic_uint DakFabricAtomicUInt;
typedef std::atomic_size_t DakFabricAtomicSize;
extern "C" {
#else
#include <stdatomic.h>
typedef atomic_uint_fast64_t DakFabricAtomicWord;
typedef atomic_uint DakFabricAtomicUInt;
typedef atomic_size_t DakFabricAtomicSize;
#endif
#define DAK_FABRIC_ABI_VERSION 1U
#define DAK_FABRIC_WORKER_IDLE 0U
#define DAK_FABRIC_WORKER_QUEUED 1U
#define DAK_FABRIC_WORKER_RUNNING 2U
#define DAK_FABRIC_WORKER_COMPLETED 3U
#define DAK_FABRIC_WORKER_FAILED 4U
#define DAK_FABRIC_WORKER_CANCELLED 5U
#define DAK_FABRIC_MAX_BARRIER_PARTICIPANTS 32U
typedef enum {
 DAK_FABRIC_OK = 0, DAK_FABRIC_INVALID_ARGUMENT, DAK_FABRIC_INVALID_STATE,
 DAK_FABRIC_STALE_GENERATION, DAK_FABRIC_GENERATION_EXHAUSTED, DAK_FABRIC_BUSY,
 DAK_FABRIC_PENDING, DAK_FABRIC_QUEUE_EMPTY, DAK_FABRIC_QUEUE_FULL,
 DAK_FABRIC_CAPACITY, DAK_FABRIC_OVERFLOW, DAK_FABRIC_DIMENSION_MISMATCH,
 DAK_FABRIC_PERMISSION_DENIED
} DakFabricStatus;
/* Generation occupies the high 32 bits; state occupies the low 32 bits. */
typedef struct { DakFabricAtomicWord word; } DakFabricAtomicState;
DakFabricStatus dak_fabric_state_init(DakFabricAtomicState *, uint32_t, uint32_t);
DakFabricStatus dak_fabric_state_load(const DakFabricAtomicState *, uint32_t *, uint32_t *);
DakFabricStatus dak_fabric_state_transition(DakFabricAtomicState *, uint32_t, uint32_t, uint32_t, uint32_t *);
/* Try-only lock. Owner ID zero is reserved; no unbounded wait occurs. */
typedef struct { DakFabricAtomicUInt locked; DakFabricAtomicUInt owner; } DakFabricLock;
DakFabricStatus dak_fabric_lock_init(DakFabricLock *);
DakFabricStatus dak_fabric_lock_try_acquire(DakFabricLock *, uint32_t);
DakFabricStatus dak_fabric_lock_release(DakFabricLock *, uint32_t);
typedef struct { DakFabricAtomicUInt count; uint32_t maximum; } DakFabricSemaphore;
DakFabricStatus dak_fabric_semaphore_init(DakFabricSemaphore *, uint32_t, uint32_t);
DakFabricStatus dak_fabric_semaphore_try_wait(DakFabricSemaphore *);
DakFabricStatus dak_fabric_semaphore_post(DakFabricSemaphore *);
/* 32 participant bits and generation are updated atomically; duplicate arrivals fail. */
typedef struct { DakFabricAtomicWord word; uint32_t participants; } DakFabricBarrier;
DakFabricStatus dak_fabric_barrier_init(DakFabricBarrier *, uint32_t, uint32_t);
DakFabricStatus dak_fabric_barrier_arrive(DakFabricBarrier *, uint32_t, uint32_t, uint32_t *, uint8_t *);
DakFabricStatus dak_fabric_worker_transition(DakFabricAtomicState *, uint32_t, uint32_t, uint32_t, uint32_t *);
/* Bounded SPSC queue. Capacity includes the reserved sentinel slot. */
typedef struct { void **slots; size_t capacity; DakFabricAtomicSize head; DakFabricAtomicSize tail; } DakFabricQueue;
DakFabricStatus dak_fabric_queue_init(DakFabricQueue *, void **, size_t);
DakFabricStatus dak_fabric_queue_push(DakFabricQueue *, void *);
DakFabricStatus dak_fabric_queue_pop(DakFabricQueue *, void **);
typedef struct { const float *data; size_t rows; size_t columns; size_t element_capacity; } DakFabricConstMatrixF32;
typedef struct { float *data; size_t rows; size_t columns; size_t element_capacity; } DakFabricMatrixF32;
DakFabricStatus dak_fabric_vector_dot_f32(const float *, const float *, size_t, float *);
DakFabricStatus dak_fabric_matmul_f32(const DakFabricConstMatrixF32 *, const DakFabricConstMatrixF32 *, DakFabricMatrixF32 *);
const char *dak_fabric_status_name(DakFabricStatus);
#ifdef __cplusplus
}
#endif
#endif
