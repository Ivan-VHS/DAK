#ifndef PYTYLIKI_HARDWARE_QUALIFICATION_H
#define PYTYLIKI_HARDWARE_QUALIFICATION_H

#include "processor.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_HWQ_MAX_ITERATIONS UINT64_C(100000000)
#define PL_HWQ_MAX_MEMORY_MIB 64u
#define PL_HWQ_MAX_MEMORY_PASSES 32u

typedef enum {
    PL_HWQ_OK = 0,
    PL_HWQ_INVALID_ARGUMENT,
    PL_HWQ_PROFILE_FAILED,
    PL_HWQ_AFFINITY_UNAVAILABLE,
    PL_HWQ_AFFINITY_APPLY_FAILED,
    PL_HWQ_BENCHMARK_FAILED,
    PL_HWQ_MEMORY_ALLOCATION_FAILED,
    PL_HWQ_MEMORY_MISMATCH,
    PL_HWQ_AFFINITY_RESTORE_FAILED
} pl_hwq_status;

typedef struct {
    uint64_t cpu_iterations;
    unsigned memory_mib;
    unsigned memory_passes;
    int pin_current_thread;
    uint32_t logical_cpu;
} pl_hwq_config;

typedef struct {
    pl_processor_snapshot profile;
    pl_suite_result benchmark;
    uint64_t memory_bytes_allocated;
    uint64_t memory_bytes_verified;
    uint64_t memory_checksum;
    uint64_t memory_mismatch_offset;
    double memory_elapsed_ms;
    unsigned memory_passes_completed;
    int affinity_requested;
    int affinity_applied;
    int affinity_restored;
    uint32_t logical_cpu;
    pl_hwq_status status;
} pl_hwq_result;

/* Exercises the real host CPU and process-owned heap memory.
 * Optional affinity is leased for this thread and restored before return.
 * No MMIO, DMA, firmware, MSR, voltage or frequency writes are performed.
 */
pl_hwq_status pl_hwq_run(const pl_hwq_config *config, pl_hwq_result *out);
const char *pl_hwq_status_name(pl_hwq_status status);

#ifdef __cplusplus
}
#endif
#endif
