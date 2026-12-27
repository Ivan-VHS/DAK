#define _POSIX_C_SOURCE 200809L

#include "hardware_qualification.h"

#include "processor_affinity.h"
#include "processor_control.h"

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define PL_HWQ_BYTES_PER_MIB UINT64_C(1048576)
#define PL_HWQ_FNV_OFFSET UINT64_C(1469598103934665603)
#define PL_HWQ_FNV_PRIME UINT64_C(1099511628211)

static double hardware_now_ms(void)
{
#if defined(_WIN32)
    LARGE_INTEGER frequency;
    LARGE_INTEGER counter;

    if (!QueryPerformanceFrequency(&frequency) || frequency.QuadPart == 0 ||
        !QueryPerformanceCounter(&counter)) {
        return (double)clock() * 1000.0 / (double)CLOCKS_PER_SEC;
    }

    return 1000.0 * (double)counter.QuadPart / (double)frequency.QuadPart;
#else
    struct timespec now;

#if defined(CLOCK_MONOTONIC)
    if (clock_gettime(CLOCK_MONOTONIC, &now) == 0) {
        return 1000.0 * (double)now.tv_sec +
               (double)now.tv_nsec / 1000000.0;
    }
#endif
    return (double)clock() * 1000.0 / (double)CLOCKS_PER_SEC;
#endif
}

static uint8_t memory_pattern(size_t offset, unsigned pass)
{
    const uint64_t position = (uint64_t)offset;

    return (uint8_t)((position * UINT64_C(131) +
                      (uint64_t)pass * UINT64_C(17) +
                      UINT64_C(0xA5)) & UINT64_C(0xFF));
}

static pl_hwq_status verify_allocated_memory(const pl_hwq_config *config,
                                              pl_hwq_result *result)
{
    const uint64_t requested_bytes =
        (uint64_t)config->memory_mib * PL_HWQ_BYTES_PER_MIB;
    const size_t byte_count = (size_t)requested_bytes;
    volatile uint8_t *memory;
    uint64_t checksum = PL_HWQ_FNV_OFFSET;
    const double started_at = hardware_now_ms();

    if ((uint64_t)byte_count != requested_bytes) {
        return PL_HWQ_INVALID_ARGUMENT;
    }

    memory = (volatile uint8_t *)malloc(byte_count);
    if (memory == NULL) {
        return PL_HWQ_MEMORY_ALLOCATION_FAILED;
    }

    result->memory_bytes_allocated = requested_bytes;

    for (unsigned pass = 0u; pass < config->memory_passes; ++pass) {
        for (size_t offset = 0u; offset < byte_count; ++offset) {
            memory[offset] = memory_pattern(offset, pass);
        }

        /* Keep the write and readback loops ordered by the compiler. */
        atomic_signal_fence(memory_order_seq_cst);

        for (size_t offset = 0u; offset < byte_count; ++offset) {
            const uint8_t observed = memory[offset];
            const uint8_t expected = memory_pattern(offset, pass);

            if (observed != expected) {
                result->memory_mismatch_offset = (uint64_t)offset;
                free((void *)memory);
                result->memory_elapsed_ms = hardware_now_ms() - started_at;
                return PL_HWQ_MEMORY_MISMATCH;
            }

            checksum ^= (uint64_t)observed;
            checksum *= PL_HWQ_FNV_PRIME;
        }

        ++result->memory_passes_completed;
        result->memory_bytes_verified += requested_bytes;
    }

    free((void *)memory);
    result->memory_checksum = checksum;
    result->memory_elapsed_ms = hardware_now_ms() - started_at;
    return PL_HWQ_OK;
}

const char *pl_hwq_status_name(pl_hwq_status status)
{
    static const char *const names[] = {
        "ok",
        "invalid-argument",
        "processor-profile-failed",
        "affinity-unavailable",
        "affinity-apply-failed",
        "benchmark-failed",
        "memory-allocation-failed",
        "memory-readback-mismatch",
        "affinity-restore-failed"
    };

    return (unsigned)status < (sizeof(names) / sizeof(names[0]))
        ? names[(unsigned)status]
        : "unknown";
}

pl_hwq_status pl_hwq_run(const pl_hwq_config *config, pl_hwq_result *out)
{
    pl_hwq_status status = PL_HWQ_OK;
    pl_tr_affinity_lease affinity_lease;
    int affinity_lease_active = 0;

    if (out == NULL) {
        return PL_HWQ_INVALID_ARGUMENT;
    }

    memset(out, 0, sizeof(*out));
    out->memory_mismatch_offset = UINT64_MAX;
    out->logical_cpu = UINT32_MAX;
    out->affinity_restored = 1;

    if (config == NULL ||
        config->cpu_iterations == 0u ||
        config->cpu_iterations > PL_HWQ_MAX_ITERATIONS ||
        config->memory_mib == 0u ||
        config->memory_mib > PL_HWQ_MAX_MEMORY_MIB ||
        config->memory_passes == 0u ||
        config->memory_passes > PL_HWQ_MAX_MEMORY_PASSES ||
        (config->pin_current_thread != 0 && config->pin_current_thread != 1)) {
        status = PL_HWQ_INVALID_ARGUMENT;
        goto finish;
    }

    out->affinity_requested = config->pin_current_thread;
    if (config->pin_current_thread != 0) {
        out->logical_cpu = config->logical_cpu;
    }

    if (pl_processor_scan(&out->profile) != 0) {
        status = PL_HWQ_PROFILE_FAILED;
        goto finish;
    }

    if (config->pin_current_thread != 0) {
        pl_tr_affinity_lease_init(&affinity_lease);

        if (pl_processor_control_operation_admit(
                PL_PROCESSOR_OP_SET_AFFINITY, 1, 1) != PL_PROCESSOR_CONTROL_OK) {
            status = PL_HWQ_AFFINITY_UNAVAILABLE;
            goto finish;
        }

        if (pl_tr_affinity_preview(0u, config->logical_cpu) != 0) {
            status = PL_HWQ_AFFINITY_UNAVAILABLE;
            goto finish;
        }

        if (pl_tr_affinity_apply_current(0u, config->logical_cpu,
                                         &affinity_lease) != 0) {
            status = PL_HWQ_AFFINITY_APPLY_FAILED;
            goto finish;
        }

        affinity_lease_active = 1;
        out->affinity_applied = 1;
        out->affinity_restored = 0;
    }

    if (pl_processor_benchmark_suite(config->cpu_iterations,
                                     config->memory_mib,
                                     config->memory_passes,
                                     &out->benchmark) != 0 ||
        out->benchmark.integrity_ok == 0) {
        status = PL_HWQ_BENCHMARK_FAILED;
        goto finish;
    }

    status = verify_allocated_memory(config, out);

finish:
    if (affinity_lease_active != 0) {
        if (pl_tr_affinity_restore_current(&affinity_lease) != 0) {
            status = PL_HWQ_AFFINITY_RESTORE_FAILED;
        } else {
            out->affinity_restored = 1;
        }
    }

    out->status = status;
    return status;
}
