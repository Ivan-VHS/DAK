#ifndef DAK_KERNEL_INVARIANTS_H
#define DAK_KERNEL_INVARIANTS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_KERNEL_MAX_WAIT_NODES 64u
#define DAK_KERNEL_MAX_WAIT_EDGES 256u
#define DAK_KERNEL_MAX_IDS 512u
#define DAK_KERNEL_CACHE_LINE_BYTES 64u

#define DUCKOS_KERNEL_CRASH_MAGIC UINT32_C(0x44435248)
#define DUCKOS_KERNEL_CRASH_VERSION 1u
#define DUCKOS_KERNEL_MAX_CRASH_CPUS 64u


typedef struct duckos_kernel_wait_edge {
    uint16_t from;
    uint16_t to;
} DAK_kernel_wait_edge;

typedef enum DAK_kernel_watchdog_action {
    DAK_KERNEL_WATCHDOG_HEALTHY = 0,
    DAK_KERNEL_WATCHDOG_CLOCK_ERROR,
    DAK_KERNEL_WATCHDOG_RESTART,
    DAK_KERNEL_WATCHDOG_ISOLATE
} DAK_kernel_watchdog_action;

typedef enum DAK_kernel_transition_result {
    DAK_KERNEL_TRANSITION_INVALID = 0,
    DAK_KERNEL_TRANSITION_APPLIED,
    DAK_KERNEL_TRANSITION_ALREADY_APPLIED
} DAK_kernel_transition_result;

/* Fixed-width crash metadata; checksum covers canonical LE fields, not padding. */
typedef struct duckos_kernel_crash_record {
    uint32_t magic;
    uint16_t version;
    uint16_t cpu_id;
    uint32_t reason_code;
    uint32_t flags;
    uint64_t sequence;
    uint64_t timestamp_ticks;
    uint64_t instruction_pointer;
    uint64_t stack_pointer;
    uint64_t fault_address;
    uint32_t checksum;
} duckos_kernel_crash_record;


/* Exact page/resource conservation: free + allocated + reserved == total. */
int DAK_kernel_memory_accounting_valid(
    uint64_t total,
    uint64_t free_pages,
    uint64_t allocated_pages,
    uint64_t reserved_pages
);

/* A monotonic counter may stay equal or advance, but must never go backwards. */
int DAK_kernel_monotonic_step_valid(uint64_t previous, uint64_t current);

int DAK_kernel_signed_resource_valid(int64_t value, uint64_t maximum);
int DAK_kernel_percent_valid(uint32_t percent);
int DAK_kernel_ratio_valid(uint64_t numerator, uint64_t denominator);
int DAK_kernel_queue_fits(uint64_t length, uint64_t capacity);

/* Validate an exclusive-upper-bound range and its required alignment. */
int DAK_kernel_aligned_range_valid(
    uint64_t base,
    uint64_t bytes,
    uint64_t limit,
    uint64_t alignment
);

/* Half-open range comparison: -1 invalid/overflow, 0 disjoint, 1 overlap. */
int DAK_kernel_ranges_overlap(
    uint64_t left_base,
    uint64_t left_bytes,
    uint64_t right_base,
    uint64_t right_bytes
);

int DAK_kernel_slice_valid(uint64_t total_bytes, uint64_t offset, uint64_t length);
int DAK_kernel_retry_allowed(uint32_t attempts, uint32_t maximum_attempts);
int DAK_kernel_frequency_slew_valid(
    uint64_t current_value,
    uint64_t requested_value,
    uint64_t maximum_step
);

/* Kahn topological check. Node identifiers are dense values in [0, node_count). */
int DAK_kernel_wait_graph_acyclic(
    uint16_t node_count,
    const DAK_kernel_wait_edge *edges,
    uint16_t edge_count
);

int DAK_kernel_interrupt_may_block(int in_interrupt, int operation_may_block);
int DAK_kernel_rights_subset(uint64_t requested_rights, uint64_t available_rights);
int DAK_kernel_user_range_valid(uint64_t base, uint64_t bytes, uint64_t user_limit);
int DAK_kernel_id_unique(
    uint64_t candidate,
    const uint64_t *active_ids,
    size_t active_count
);

int DAK_kernel_cacheline_separated(
    uintptr_t left_address,
    uintptr_t right_address,
    size_t cache_line_bytes
);

DAK_kernel_transition_result DAK_kernel_apply_transition(
    uint32_t *current_state,
    uint32_t expected_state,
    uint32_t next_state
);

DAK_kernel_watchdog_action DAK_kernel_watchdog_decide(
    uint64_t last_heartbeat,
    uint64_t now,
    uint64_t timeout,
    uint32_t restart_count,
    uint32_t restart_limit
);

/* Deterministic integer smoothing. Returns zero for an invalid window. */
int DAK_kernel_average_step(
    uint64_t previous,
    uint64_t sample,
    uint64_t window,
    uint64_t *result
);

/* CRC-32/ISO-HDLC for accidental corruption detection, not authentication. */
uint32_t DAK_kernel_crc32(const void *data, size_t length);

/* Seal detects accidental corruption; it is not a digital signature. */
int duckos_kernel_crash_record_seal(duckos_kernel_crash_record *record);
int duckos_kernel_crash_record_valid(const duckos_kernel_crash_record *record);


#ifdef __cplusplus
}
#endif

#endif
