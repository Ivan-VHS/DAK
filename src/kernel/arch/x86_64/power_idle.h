#ifndef DAK_X86_64_POWER_IDLE_H
#define DAK_X86_64_POWER_IDLE_H

#include <stdint.h>

#include "duckos/power.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DAK_X86_IDLE_OK = 0,
    DAK_X86_IDLE_INVALID_ARGUMENT,
    DAK_X86_IDLE_INVALID_STATE,
    DAK_X86_IDLE_UNSUPPORTED
} dak_x86_idle_status;

typedef int (*dak_x86_idle_revalidate_fn)(
    void *context, uint32_t cpu_id, uint64_t wake_deadline_ns);

typedef struct {
    void *context;
    uint32_t logical_cpu_count;
    uint64_t lapic_ready_mask;
    uint64_t local_timer_armed_mask;
    uint64_t wake_ipi_ready_mask;
    dak_x86_idle_revalidate_fn revalidate;
} dak_x86_power_idle_backend;

/*
 * Pure admission helper. The caller supplies the saved RFLAGS value so this
 * contract can be tested without executing privileged instructions.
 */
dak_x86_idle_status dak_x86_64_idle_admission(
    const dak_x86_power_idle_backend *backend, uint32_t cpu_id,
    duckos_power_idle_depth depth, uint64_t wake_deadline_ns,
    uint64_t entry_rflags);

/*
 * duckos_power_platform_ops.enter_idle-compatible callback.
 * It preserves the caller's IF=0 state and performs one atomic sti; hlt; cli.
 * Deep C-states remain unsupported until a qualified ACPI idle driver exists.
 */
duckos_power_status dak_x86_64_power_enter_idle(
    void *context, uint32_t cpu_id, duckos_power_idle_depth depth,
    uint64_t wake_deadline_ns);

#ifdef __cplusplus
}
#endif
#endif
