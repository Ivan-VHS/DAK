#include "dak/reaper/execution_fabric.h"
#include <stdint.h>

static uint64_t pack_state(uint32_t generation, uint32_t value) {
    return ((uint64_t)generation << 32U) | (uint64_t)value;
}

DakFabricStatus dak_fabric_state_init(DakFabricAtomicState *state, uint32_t generation, uint32_t value) {
    if (state == NULL || generation == 0U) return DAK_FABRIC_INVALID_ARGUMENT;
    atomic_init(&state->word, pack_state(generation, value));
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_state_load(const DakFabricAtomicState *state, uint32_t *generation, uint32_t *value) {
    if (state == NULL || generation == NULL || value == NULL) return DAK_FABRIC_INVALID_ARGUMENT;
    const uint64_t word = atomic_load_explicit(&state->word, memory_order_acquire);
    *generation = (uint32_t)(word >> 32U);
    *value = (uint32_t)word;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_state_transition(DakFabricAtomicState *state, uint32_t expected_generation,
    uint32_t expected_value, uint32_t next_value, uint32_t *next_generation) {
    if (state == NULL || next_generation == NULL || expected_generation == 0U)
        return DAK_FABRIC_INVALID_ARGUMENT;
    uint64_t expected = atomic_load_explicit(&state->word, memory_order_acquire);
    for (;;) {
        const uint32_t actual_generation = (uint32_t)(expected >> 32U);
        const uint32_t actual_value = (uint32_t)expected;
        if (actual_generation != expected_generation) return DAK_FABRIC_STALE_GENERATION;
        if (actual_value != expected_value) return DAK_FABRIC_INVALID_STATE;
        if (actual_generation == UINT32_MAX) return DAK_FABRIC_GENERATION_EXHAUSTED;
        const uint64_t desired = pack_state(actual_generation + 1U, next_value);
        if (atomic_compare_exchange_weak_explicit(&state->word, &expected, desired,
                memory_order_acq_rel, memory_order_acquire)) {
            *next_generation = actual_generation + 1U;
            return DAK_FABRIC_OK;
        }
    }
}

DakFabricStatus dak_fabric_lock_init(DakFabricLock *lock) {
    if (lock == NULL) return DAK_FABRIC_INVALID_ARGUMENT;
    atomic_init(&lock->locked, 0U);
    atomic_init(&lock->owner, 0U);
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_lock_try_acquire(DakFabricLock *lock, uint32_t owner_id) {
    if (lock == NULL || owner_id == 0U) return DAK_FABRIC_INVALID_ARGUMENT;
    unsigned int expected = 0U;
    if (!atomic_compare_exchange_strong_explicit(&lock->locked, &expected, 1U,
            memory_order_acquire, memory_order_relaxed))
        return DAK_FABRIC_BUSY;
    atomic_store_explicit(&lock->owner, owner_id, memory_order_relaxed);
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_lock_release(DakFabricLock *lock, uint32_t owner_id) {
    if (lock == NULL || owner_id == 0U) return DAK_FABRIC_INVALID_ARGUMENT;
    if (atomic_load_explicit(&lock->owner, memory_order_relaxed) != owner_id)
        return DAK_FABRIC_PERMISSION_DENIED;
    atomic_store_explicit(&lock->owner, 0U, memory_order_relaxed);
    atomic_store_explicit(&lock->locked, 0U, memory_order_release);
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_semaphore_init(DakFabricSemaphore *semaphore,
    uint32_t initial_count, uint32_t maximum) {
    if (semaphore == NULL || maximum == 0U || initial_count > maximum)
        return DAK_FABRIC_INVALID_ARGUMENT;
    atomic_init(&semaphore->count, initial_count);
    semaphore->maximum = maximum;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_semaphore_try_wait(DakFabricSemaphore *semaphore) {
    if (semaphore == NULL || semaphore->maximum == 0U) return DAK_FABRIC_INVALID_ARGUMENT;
    unsigned int current = atomic_load_explicit(&semaphore->count, memory_order_acquire);
    for (;;) {
        if (current == 0U) return DAK_FABRIC_QUEUE_EMPTY;
        if (atomic_compare_exchange_weak_explicit(&semaphore->count, &current, current - 1U,
                memory_order_acq_rel, memory_order_acquire))
            return DAK_FABRIC_OK;
    }
}

DakFabricStatus dak_fabric_semaphore_post(DakFabricSemaphore *semaphore) {
    if (semaphore == NULL || semaphore->maximum == 0U) return DAK_FABRIC_INVALID_ARGUMENT;
    unsigned int current = atomic_load_explicit(&semaphore->count, memory_order_acquire);
    for (;;) {
        if (current >= semaphore->maximum) return DAK_FABRIC_CAPACITY;
        if (atomic_compare_exchange_weak_explicit(&semaphore->count, &current, current + 1U,
                memory_order_acq_rel, memory_order_acquire))
            return DAK_FABRIC_OK;
    }
}

DakFabricStatus dak_fabric_barrier_init(DakFabricBarrier *barrier,
    uint32_t participants, uint32_t generation) {
    if (barrier == NULL || participants == 0U ||
        participants > DAK_FABRIC_MAX_BARRIER_PARTICIPANTS || generation == 0U)
        return DAK_FABRIC_INVALID_ARGUMENT;
    barrier->participants = participants;
    atomic_init(&barrier->word, pack_state(generation, 0U));
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_barrier_arrive(DakFabricBarrier *barrier,
    uint32_t expected_generation, uint32_t participant_index,
    uint32_t *observed_generation, uint8_t *released) {
    if (barrier == NULL || observed_generation == NULL || released == NULL ||
        barrier->participants == 0U ||
        barrier->participants > DAK_FABRIC_MAX_BARRIER_PARTICIPANTS ||
        expected_generation == 0U || participant_index >= barrier->participants)
        return DAK_FABRIC_INVALID_ARGUMENT;

    const uint32_t participant_bit = UINT32_C(1) << participant_index;
    const uint32_t complete_mask = barrier->participants == DAK_FABRIC_MAX_BARRIER_PARTICIPANTS
        ? UINT32_MAX : (UINT32_C(1) << barrier->participants) - 1U;
    uint64_t current = atomic_load_explicit(&barrier->word, memory_order_acquire);
    for (;;) {
        const uint32_t generation = (uint32_t)(current >> 32U);
        const uint32_t arrived_mask = (uint32_t)current;
        if (generation != expected_generation) return DAK_FABRIC_STALE_GENERATION;
        if ((arrived_mask & participant_bit) != 0U) return DAK_FABRIC_INVALID_STATE;
        const uint32_t next_mask = arrived_mask | participant_bit;
        if (next_mask == complete_mask) {
            if (generation == UINT32_MAX) return DAK_FABRIC_GENERATION_EXHAUSTED;
            const uint64_t next = pack_state(generation + 1U, 0U);
            if (atomic_compare_exchange_weak_explicit(&barrier->word, &current, next,
                    memory_order_acq_rel, memory_order_acquire)) {
                *observed_generation = generation + 1U;
                *released = 1U;
                return DAK_FABRIC_OK;
            }
        } else {
            const uint64_t next = pack_state(generation, next_mask);
            if (atomic_compare_exchange_weak_explicit(&barrier->word, &current, next,
                    memory_order_acq_rel, memory_order_acquire)) {
                *observed_generation = generation;
                *released = 0U;
                return DAK_FABRIC_PENDING;
            }
        }
    }
}

static int worker_transition_allowed(uint32_t current, uint32_t next) {
    if (current == DAK_FABRIC_WORKER_IDLE) return next == DAK_FABRIC_WORKER_QUEUED;
    if (current == DAK_FABRIC_WORKER_QUEUED)
        return next == DAK_FABRIC_WORKER_RUNNING || next == DAK_FABRIC_WORKER_CANCELLED;
    if (current == DAK_FABRIC_WORKER_RUNNING)
        return next == DAK_FABRIC_WORKER_COMPLETED || next == DAK_FABRIC_WORKER_FAILED ||
               next == DAK_FABRIC_WORKER_CANCELLED;
    return 0;
}

DakFabricStatus dak_fabric_worker_transition(DakFabricAtomicState *worker,
    uint32_t expected_generation, uint32_t expected_state, uint32_t next_state,
    uint32_t *next_generation) {
    if (!worker_transition_allowed(expected_state, next_state)) return DAK_FABRIC_INVALID_STATE;
    return dak_fabric_state_transition(worker, expected_generation, expected_state,
        next_state, next_generation);
}

DakFabricStatus dak_fabric_queue_init(DakFabricQueue *queue, void **storage, size_t capacity) {
    if (queue == NULL || storage == NULL || capacity < 2U) return DAK_FABRIC_INVALID_ARGUMENT;
    for (size_t index = 0U; index < capacity; ++index) storage[index] = NULL;
    queue->slots = storage;
    queue->capacity = capacity;
    atomic_init(&queue->head, 0U);
    atomic_init(&queue->tail, 0U);
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_queue_push(DakFabricQueue *queue, void *item) {
    if (queue == NULL || queue->slots == NULL || queue->capacity < 2U || item == NULL)
        return DAK_FABRIC_INVALID_ARGUMENT;
    const size_t head = atomic_load_explicit(&queue->head, memory_order_relaxed);
    size_t next = head + 1U;
    if (next == queue->capacity) next = 0U;
    if (next == atomic_load_explicit(&queue->tail, memory_order_acquire))
        return DAK_FABRIC_QUEUE_FULL;
    queue->slots[head] = item;
    atomic_store_explicit(&queue->head, next, memory_order_release);
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_queue_pop(DakFabricQueue *queue, void **item) {
    if (queue == NULL || item == NULL || queue->slots == NULL || queue->capacity < 2U)
        return DAK_FABRIC_INVALID_ARGUMENT;
    const size_t tail = atomic_load_explicit(&queue->tail, memory_order_relaxed);
    if (tail == atomic_load_explicit(&queue->head, memory_order_acquire))
        return DAK_FABRIC_QUEUE_EMPTY;
    *item = queue->slots[tail];
    queue->slots[tail] = NULL;
    size_t next = tail + 1U;
    if (next == queue->capacity) next = 0U;
    atomic_store_explicit(&queue->tail, next, memory_order_release);
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_vector_dot_f32(const float *left, const float *right,
    size_t length, float *result) {
    if (result == NULL || (length != 0U && (left == NULL || right == NULL)))
        return DAK_FABRIC_INVALID_ARGUMENT;
    if (length > SIZE_MAX / sizeof(float)) return DAK_FABRIC_OVERFLOW;
    double sum = 0.0;
    for (size_t index = 0U; index < length; ++index)
        sum += (double)left[index] * (double)right[index];
    *result = (float)sum;
    return DAK_FABRIC_OK;
}

static int matrix_byte_range(const void *data, size_t rows, size_t columns,
    size_t capacity, size_t *bytes, uintptr_t *begin, uintptr_t *end) {
    if (data == NULL || rows == 0U || columns == 0U || rows > SIZE_MAX / columns)
        return 0;
    const size_t elements = rows * columns;
    if (elements > capacity || elements > SIZE_MAX / sizeof(float)) return 0;
    *bytes = elements * sizeof(float);
    *begin = (uintptr_t)data;
    if (*bytes > UINTPTR_MAX - *begin) return 0;
    *end = *begin + *bytes;
    return 1;
}

static int ranges_overlap(uintptr_t a0, uintptr_t a1, uintptr_t b0, uintptr_t b1) {
    return a0 < b1 && b0 < a1;
}

DakFabricStatus dak_fabric_matmul_f32(const DakFabricConstMatrixF32 *left,
    const DakFabricConstMatrixF32 *right, DakFabricMatrixF32 *output) {
    if (left == NULL || right == NULL || output == NULL) return DAK_FABRIC_INVALID_ARGUMENT;
    if (left->columns != right->rows || output->rows != left->rows ||
        output->columns != right->columns) return DAK_FABRIC_DIMENSION_MISMATCH;
    size_t left_bytes = 0U, right_bytes = 0U, output_bytes = 0U;
    uintptr_t left_begin = 0U, left_end = 0U, right_begin = 0U, right_end = 0U;
    uintptr_t output_begin = 0U, output_end = 0U;
    if (!matrix_byte_range(left->data, left->rows, left->columns, left->element_capacity,
            &left_bytes, &left_begin, &left_end) ||
        !matrix_byte_range(right->data, right->rows, right->columns, right->element_capacity,
            &right_bytes, &right_begin, &right_end) ||
        !matrix_byte_range(output->data, output->rows, output->columns, output->element_capacity,
            &output_bytes, &output_begin, &output_end))
        return DAK_FABRIC_CAPACITY;
    (void)left_bytes;
    (void)right_bytes;
    (void)output_bytes;
    if (ranges_overlap(output_begin, output_end, left_begin, left_end) ||
        ranges_overlap(output_begin, output_end, right_begin, right_end))
        return DAK_FABRIC_INVALID_ARGUMENT;
    for (size_t row = 0U; row < output->rows; ++row) {
        for (size_t column = 0U; column < output->columns; ++column) {
            double sum = 0.0;
            for (size_t inner = 0U; inner < left->columns; ++inner)
                sum += (double)left->data[row * left->columns + inner] *
                       (double)right->data[inner * right->columns + column];
            output->data[row * output->columns + column] = (float)sum;
        }
    }
    return DAK_FABRIC_OK;
}

const char *dak_fabric_status_name(DakFabricStatus status) {
    switch (status) {
    case DAK_FABRIC_OK: return "ok";
    case DAK_FABRIC_INVALID_ARGUMENT: return "invalid_argument";
    case DAK_FABRIC_INVALID_STATE: return "invalid_state";
    case DAK_FABRIC_STALE_GENERATION: return "stale_generation";
    case DAK_FABRIC_GENERATION_EXHAUSTED: return "generation_exhausted";
    case DAK_FABRIC_BUSY: return "busy";
    case DAK_FABRIC_PENDING: return "pending";
    case DAK_FABRIC_QUEUE_EMPTY: return "queue_empty";
    case DAK_FABRIC_QUEUE_FULL: return "queue_full";
    case DAK_FABRIC_CAPACITY: return "capacity";
    case DAK_FABRIC_OVERFLOW: return "overflow";
    case DAK_FABRIC_DIMENSION_MISMATCH: return "dimension_mismatch";
    case DAK_FABRIC_PERMISSION_DENIED: return "permission_denied";
    default: return "unknown";
    }
}
