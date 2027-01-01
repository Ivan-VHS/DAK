#include "invariants.h"

#include <stdint.h>

static int add_overflow_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) return 1;
    *result = left + right;
    return 0;
}

int DAK_kernel_memory_accounting_valid(
    uint64_t total,
    uint64_t free_pages,
    uint64_t allocated_pages,
    uint64_t reserved_pages
) {
    uint64_t accounted = 0u;
    if (total == 0u) return 0;
    if (add_overflow_u64(free_pages, allocated_pages, &accounted)) return 0;
    if (add_overflow_u64(accounted, reserved_pages, &accounted)) return 0;
    return accounted == total;
}

int DAK_kernel_monotonic_step_valid(uint64_t previous, uint64_t current) {
    return current >= previous;
}

int DAK_kernel_signed_resource_valid(int64_t value, uint64_t maximum) {
    return value >= 0 && (uint64_t)value <= maximum;
}

int DAK_kernel_percent_valid(uint32_t percent) {
    return percent <= 100u;
}

int DAK_kernel_ratio_valid(uint64_t numerator, uint64_t denominator) {
    return denominator != 0u && numerator <= denominator;
}

int DAK_kernel_queue_fits(uint64_t length, uint64_t capacity) {
    return capacity != 0u && length <= capacity;
}

int DAK_kernel_aligned_range_valid(
    uint64_t base,
    uint64_t bytes,
    uint64_t limit,
    uint64_t alignment
) {
    if (bytes == 0u || alignment == 0u) return 0;
    if ((alignment & (alignment - 1u)) != 0u) return 0;
    if ((base & (alignment - 1u)) != 0u) return 0;
    if (base > limit) return 0;
    if (bytes > limit - base) return 0;
    return 1;
}

int DAK_kernel_ranges_overlap(
    uint64_t left_base,
    uint64_t left_bytes,
    uint64_t right_base,
    uint64_t right_bytes
) {
    uint64_t left_end;
    uint64_t right_end;

    if (left_bytes == 0u || right_bytes == 0u ||
        add_overflow_u64(left_base, left_bytes, &left_end) ||
        add_overflow_u64(right_base, right_bytes, &right_end)) {
        return -1;
    }

    return left_base < right_end && right_base < left_end;
}

int DAK_kernel_slice_valid(uint64_t total_bytes, uint64_t offset, uint64_t length) {
    if (offset > total_bytes) return 0;
    return length <= total_bytes - offset;
}

int DAK_kernel_retry_allowed(uint32_t attempts, uint32_t maximum_attempts) {
    return maximum_attempts != 0u && attempts < maximum_attempts;
}

int DAK_kernel_frequency_slew_valid(
    uint64_t current_value,
    uint64_t requested_value,
    uint64_t maximum_step
) {
    const uint64_t difference = current_value >= requested_value
        ? current_value - requested_value
        : requested_value - current_value;
    return difference <= maximum_step;
}

int DAK_kernel_wait_graph_acyclic(
    uint16_t node_count,
    const DAK_kernel_wait_edge *edges,
    uint16_t edge_count
) {
    uint16_t indegree[DAK_KERNEL_MAX_WAIT_NODES] = {0u};
    uint16_t ready[DAK_KERNEL_MAX_WAIT_NODES];
    uint16_t ready_head = 0u;
    uint16_t ready_tail = 0u;
    uint16_t processed = 0u;

    if (node_count > DAK_KERNEL_MAX_WAIT_NODES ||
        edge_count > DAK_KERNEL_MAX_WAIT_EDGES) {
        return 0;
    }
    if (edge_count != 0u && edges == NULL) return 0;
    if (node_count == 0u) return edge_count == 0u;

    for (uint16_t index = 0u; index < edge_count; ++index) {
        if (edges[index].from >= node_count || edges[index].to >= node_count) {
            return 0;
        }
        if (indegree[edges[index].to] == UINT16_MAX) return 0;
        ++indegree[edges[index].to];
    }

    for (uint16_t node = 0u; node < node_count; ++node) {
        if (indegree[node] == 0u) ready[ready_tail++] = node;
    }

    while (ready_head < ready_tail) {
        const uint16_t node = ready[ready_head++];
        ++processed;

        for (uint16_t index = 0u; index < edge_count; ++index) {
            if (edges[index].from != node) continue;
            const uint16_t target = edges[index].to;
            if (indegree[target] == 0u) return 0;
            --indegree[target];
            if (indegree[target] == 0u) {
                if (ready_tail >= DAK_KERNEL_MAX_WAIT_NODES) return 0;
                ready[ready_tail++] = target;
            }
        }
    }

    return processed == node_count;
}

int DAK_kernel_interrupt_may_block(int in_interrupt, int operation_may_block) {
    if (in_interrupt != 0 && in_interrupt != 1) return 0;
    if (operation_may_block != 0 && operation_may_block != 1) return 0;
    return in_interrupt == 0 || operation_may_block == 0;
}

int DAK_kernel_rights_subset(uint64_t requested_rights, uint64_t available_rights) {
    return (requested_rights & ~available_rights) == 0u;
}

int DAK_kernel_user_range_valid(uint64_t base, uint64_t bytes, uint64_t user_limit) {
    if (base == 0u || bytes == 0u || base > user_limit) return 0;
    return bytes <= user_limit - base;
}

int DAK_kernel_id_unique(
    uint64_t candidate,
    const uint64_t *active_ids,
    size_t active_count
) {
    if (candidate == 0u || active_count > DAK_KERNEL_MAX_IDS) return 0;
    if (active_count != 0u && active_ids == NULL) return 0;

    for (size_t index = 0u; index < active_count; ++index) {
        if (active_ids[index] == candidate) return 0;
    }
    return 1;
}

int DAK_kernel_cacheline_separated(
    uintptr_t left_address,
    uintptr_t right_address,
    size_t cache_line_bytes
) {
    if (cache_line_bytes == 0u ||
        (cache_line_bytes & (cache_line_bytes - 1u)) != 0u) {
        return 0;
    }
    return (left_address / cache_line_bytes) != (right_address / cache_line_bytes);
}

DAK_kernel_transition_result DAK_kernel_apply_transition(
    uint32_t *current_state,
    uint32_t expected_state,
    uint32_t next_state
) {
    if (current_state == NULL) return DAK_KERNEL_TRANSITION_INVALID;
    if (*current_state == next_state) return DAK_KERNEL_TRANSITION_ALREADY_APPLIED;
    if (*current_state != expected_state) return DAK_KERNEL_TRANSITION_INVALID;
    *current_state = next_state;
    return DAK_KERNEL_TRANSITION_APPLIED;
}

DAK_kernel_watchdog_action DAK_kernel_watchdog_decide(
    uint64_t last_heartbeat,
    uint64_t now,
    uint64_t timeout,
    uint32_t restart_count,
    uint32_t restart_limit
) {
    if (now < last_heartbeat || timeout == 0u) {
        return DAK_KERNEL_WATCHDOG_CLOCK_ERROR;
    }
    if (now - last_heartbeat < timeout) {
        return DAK_KERNEL_WATCHDOG_HEALTHY;
    }
    if (restart_count < restart_limit) return DAK_KERNEL_WATCHDOG_RESTART;
    return DAK_KERNEL_WATCHDOG_ISOLATE;
}

int DAK_kernel_average_step(
    uint64_t previous,
    uint64_t sample,
    uint64_t window,
    uint64_t *result
) {
    if (result == NULL || window == 0u) return 0;
    if (sample >= previous) {
        *result = previous + (sample - previous) / window;
    } else {
        *result = previous - (previous - sample) / window;
    }
    return 1;
}

uint32_t DAK_kernel_crc32(const void *data, size_t length) {
    if (data == NULL && length != 0u) return 0u;

    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t crc = 0xffffffffu;
    for (size_t index = 0u; index < length; ++index) {
        crc ^= bytes[index];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1u) ^ (0xedb88320u & mask);
        }
    }
    return ~crc;
}

static void store_u16_le(uint8_t *destination, uint16_t value) {
    destination[0] = (uint8_t)(value & UINT16_C(0xff));
    destination[1] = (uint8_t)(value >> 8u);
}

static void store_u32_le(uint8_t *destination, uint32_t value) {
    for (uint8_t index = 0u; index < 4u; ++index) {
        destination[index] = (uint8_t)(value >> (index * 8u));
    }
}

static void store_u64_le(uint8_t *destination, uint64_t value) {
    for (uint8_t index = 0u; index < 8u; ++index) {
        destination[index] = (uint8_t)(value >> (index * 8u));
    }
}

static uint32_t crash_record_checksum(const duckos_kernel_crash_record *record) {
    uint8_t wire[56];
    size_t offset = 0u;

    store_u32_le(&wire[offset], record->magic);
    offset += 4u;
    store_u16_le(&wire[offset], record->version);
    offset += 2u;
    store_u16_le(&wire[offset], record->cpu_id);
    offset += 2u;
    store_u32_le(&wire[offset], record->reason_code);
    offset += 4u;
    store_u32_le(&wire[offset], record->flags);
    offset += 4u;
    store_u64_le(&wire[offset], record->sequence);
    offset += 8u;
    store_u64_le(&wire[offset], record->timestamp_ticks);
    offset += 8u;
    store_u64_le(&wire[offset], record->instruction_pointer);
    offset += 8u;
    store_u64_le(&wire[offset], record->stack_pointer);
    offset += 8u;
    store_u64_le(&wire[offset], record->fault_address);

    return duckos_kernel_crc32(wire, sizeof wire);
}

int duckos_kernel_crash_record_seal(duckos_kernel_crash_record *record) {
    if (record == NULL || record->cpu_id >= DUCKOS_KERNEL_MAX_CRASH_CPUS ||
        record->reason_code == 0u || record->sequence == 0u) {
        return 0;
    }

    record->magic = DUCKOS_KERNEL_CRASH_MAGIC;
    record->version = DUCKOS_KERNEL_CRASH_VERSION;
    record->checksum = crash_record_checksum(record);
    return 1;
}

int duckos_kernel_crash_record_valid(const duckos_kernel_crash_record *record) {
    if (record == NULL ||
        record->magic != DUCKOS_KERNEL_CRASH_MAGIC ||
        record->version != DUCKOS_KERNEL_CRASH_VERSION ||
        record->cpu_id >= DUCKOS_KERNEL_MAX_CRASH_CPUS ||
        record->reason_code == 0u ||
        record->sequence == 0u) {
        return 0;
    }
    return record->checksum == crash_record_checksum(record);
}

