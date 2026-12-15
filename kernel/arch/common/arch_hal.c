#include "arch_hal.h"

static int versioned_struct_is_valid(
    uint32_t version,
    uint32_t struct_size,
    size_t required_size
) {
    return version == DAK_ARCH_HAL_ABI_VERSION &&
        (size_t)struct_size >= required_size;
}

static int page_sizes_are_valid(const dak_arch_memory_ops *memory) {
    if (memory->supported_page_sizes == NULL ||
        memory->supported_page_size_count == 0U) {
        return 0;
    }

    for (size_t index = 0U; index < memory->supported_page_size_count; ++index) {
        const uint64_t page_size = memory->supported_page_sizes[index];
        if (page_size == 0U || (page_size & (page_size - UINT64_C(1))) != 0U) {
            return 0;
        }
    }

    return 1;
}

static int cpu_ops_are_valid(const dak_arch_cpu_ops *cpu) {
    if (cpu == NULL) return 0;
    if (!versioned_struct_is_valid(
            cpu->abi_version, cpu->struct_size, sizeof(*cpu))) {
        return 0;
    }

    return cpu->current_logical_cpu_id != NULL &&
        cpu->cpu_relax != NULL &&
        cpu->interrupt_save_disable != NULL &&
        cpu->interrupt_restore != NULL &&
        cpu->memory_barrier != NULL;
}

static int memory_ops_are_valid(const dak_arch_memory_ops *memory, int require_smp) {
    if (memory == NULL) return 0;
    if (!versioned_struct_is_valid(
            memory->abi_version, memory->struct_size, sizeof(*memory))) {
        return 0;
    }
    if (!page_sizes_are_valid(memory)) return 0;

    if (memory->map_range == NULL ||
        memory->unmap_range == NULL ||
        memory->protect_range == NULL ||
        memory->invalidate_local_tlb == NULL) {
        return 0;
    }

    if (require_smp && memory->shootdown_tlb == NULL) return 0;
    return 1;
}

static int interrupt_ops_are_valid(const dak_arch_interrupt_ops *interrupts,
                                   int require_smp) {
    if (interrupts == NULL) return 0;
    if (!versioned_struct_is_valid(
            interrupts->abi_version, interrupts->struct_size,
            sizeof(*interrupts))) {
        return 0;
    }

    if (interrupts->initialize == NULL ||
        interrupts->mask == NULL ||
        interrupts->unmask == NULL ||
        interrupts->acknowledge == NULL) {
        return 0;
    }

    if (require_smp && interrupts->send_ipi == NULL) return 0;
    return 1;
}

static int timer_ops_are_valid(const dak_arch_timer_ops *timer) {
    if (timer == NULL) return 0;
    if (!versioned_struct_is_valid(
            timer->abi_version, timer->struct_size, sizeof(*timer))) {
        return 0;
    }

    return timer->read_counter != NULL &&
        timer->read_frequency_hz != NULL &&
        timer->program_deadline != NULL;
}

static int smp_ops_are_valid(const dak_arch_smp_ops *smp) {
    if (smp == NULL) return 0;
    if (!versioned_struct_is_valid(
            smp->abi_version, smp->struct_size, sizeof(*smp))) {
        return 0;
    }

    return smp->start_cpu != NULL;
}

int dak_arch_hal_validate(const dak_arch_hal *hal) {
    if (hal == NULL) return 0;
    if (!versioned_struct_is_valid(
            hal->abi_version, hal->struct_size, sizeof(*hal))) {
        return 0;
    }
    if (!dak_cpu_architecture_is_known(hal->architecture)) return 0;
    if (hal->byte_order != DAK_CPU_BYTE_ORDER_LITTLE &&
        hal->byte_order != DAK_CPU_BYTE_ORDER_BIG) {
        return 0;
    }
    if ((hal->capabilities & ~DAK_ARCH_CAP_KNOWN_MASK) != 0U) return 0;
    if (!cpu_ops_are_valid(hal->cpu)) return 0;

    const int has_mmu = (hal->capabilities & DAK_ARCH_CAP_MMU) != 0U;
    const int has_interrupts = (hal->capabilities & DAK_ARCH_CAP_INTERRUPTS) != 0U;
    const int has_timer = (hal->capabilities & DAK_ARCH_CAP_TIMER) != 0U;
    const int has_smp = (hal->capabilities & DAK_ARCH_CAP_SMP) != 0U;
    const int has_hotplug = (hal->capabilities & DAK_ARCH_CAP_CPU_HOTPLUG) != 0U;

    if (has_mmu && !memory_ops_are_valid(hal->memory, has_smp)) return 0;
    if (has_interrupts &&
        !interrupt_ops_are_valid(hal->interrupts, has_smp)) return 0;
    if (has_timer && !timer_ops_are_valid(hal->timer)) return 0;
    if (has_smp) {
        if (!has_mmu || !has_interrupts || !smp_ops_are_valid(hal->smp)) return 0;
    }
    if (has_hotplug && !has_smp) return 0;

    return 1;
}
