#include "power_idle.h"

#define X86_RFLAGS_IF (UINT64_C(1) << 9U)

dak_x86_idle_status dak_x86_64_idle_admission(
    const dak_x86_power_idle_backend *backend, uint32_t cpu_id,
    duckos_power_idle_depth depth, uint64_t wake_deadline_ns,
    uint64_t entry_rflags) {
    uint64_t cpu_bit;
    if (backend == NULL || backend->logical_cpu_count == 0U ||
        backend->logical_cpu_count > DUCKOS_POWER_MAX_CPUS ||
        cpu_id >= backend->logical_cpu_count || wake_deadline_ns == 0U) {
        return DAK_X86_IDLE_INVALID_ARGUMENT;
    }
    if (depth == DUCKOS_POWER_IDLE_DEEP) return DAK_X86_IDLE_UNSUPPORTED;
    if (depth != DUCKOS_POWER_IDLE_HALT) return DAK_X86_IDLE_INVALID_ARGUMENT;
    if ((entry_rflags & X86_RFLAGS_IF) != 0U) return DAK_X86_IDLE_INVALID_STATE;

    cpu_bit = UINT64_C(1) << cpu_id;
    if ((backend->lapic_ready_mask & cpu_bit) == 0U ||
        (backend->local_timer_armed_mask & cpu_bit) == 0U ||
        (backend->wake_ipi_ready_mask & cpu_bit) == 0U ||
        backend->revalidate == NULL) {
        return DAK_X86_IDLE_UNSUPPORTED;
    }
    return DAK_X86_IDLE_OK;
}

duckos_power_status dak_x86_64_power_enter_idle(
    void *context, uint32_t cpu_id, duckos_power_idle_depth depth,
    uint64_t wake_deadline_ns) {
    dak_x86_power_idle_backend *backend = (dak_x86_power_idle_backend *)context;
    uint64_t entry_rflags;
    dak_x86_idle_status admission;
    if (backend == NULL) return DUCKOS_POWER_INVALID_ARGUMENT;
    __asm__ volatile ("pushfq; popq %0" : "=r"(entry_rflags) : : "memory");
    admission = dak_x86_64_idle_admission(
        backend, cpu_id, depth, wake_deadline_ns, entry_rflags);
    if (admission == DAK_X86_IDLE_UNSUPPORTED) return DUCKOS_POWER_UNSUPPORTED;
    if (admission == DAK_X86_IDLE_INVALID_ARGUMENT) return DUCKOS_POWER_INVALID_ARGUMENT;
    if (admission != DAK_X86_IDLE_OK) return DUCKOS_POWER_INVALID_STATE;

    /* The timer and IPI providers recheck the scheduler and armed wake route
       with maskable interrupts still disabled immediately before this pair. */
    if (backend->revalidate(backend->context, cpu_id, wake_deadline_ns) == 0)
        return DUCKOS_POWER_INVALID_STATE;

    __asm__ volatile ("sti; hlt; cli" : : : "memory");
    return DUCKOS_POWER_OK;
}
