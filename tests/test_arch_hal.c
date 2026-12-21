#include "arch_hal.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

static int mock_cpu_id(void *context, uint64_t *out_id) {
    (void)context;
    if (out_id == NULL) return 0;
    *out_id = UINT64_C(0x100000002);
    return 1;
}

static void mock_relax(void *context) { (void)context; }
static uint64_t mock_irq_save(void *context) { (void)context; return 0U; }
static void mock_irq_restore(void *context, uint64_t state) {
    (void)context; (void)state;
}
static void mock_barrier(void *context, dak_arch_memory_order order) {
    (void)context; (void)order;
}

static int mock_map(void *context, uint64_t va, uint64_t pa,
                    uint64_t bytes, uint64_t flags) {
    (void)context; (void)va; (void)pa; (void)bytes; (void)flags; return 1;
}
static int mock_unmap(void *context, uint64_t va, uint64_t bytes) {
    (void)context; (void)va; (void)bytes; return 1;
}
static int mock_protect(void *context, uint64_t va, uint64_t bytes, uint64_t flags) {
    (void)context; (void)va; (void)bytes; (void)flags; return 1;
}
static int mock_tlb_local(void *context, uint64_t va, uint64_t bytes) {
    (void)context; (void)va; (void)bytes; return 1;
}
static int mock_tlb_shootdown(void *context, const uint64_t *ids, size_t count,
                              uint64_t va, uint64_t bytes) {
    (void)context; (void)ids; (void)count; (void)va; (void)bytes; return 1;
}

static int mock_init_interrupts(void *context) { (void)context; return 1; }
static int mock_vector(void *context, uint32_t vector) {
    (void)context; (void)vector; return 1;
}
static int mock_ipi(void *context, uint64_t cpu_id, uint32_t vector) {
    (void)context; (void)cpu_id; (void)vector; return 1;
}

static int mock_read_counter(void *context, uint64_t *out_counter) {
    (void)context; if (out_counter == NULL) return 0; *out_counter = 1U; return 1;
}
static int mock_read_frequency(void *context, uint64_t *out_frequency) {
    (void)context; if (out_frequency == NULL) return 0;
    *out_frequency = UINT64_C(1000000000); return 1;
}
static int mock_program_deadline(void *context, uint64_t deadline) {
    (void)context; (void)deadline; return 1;
}
static int mock_start_cpu(void *context, uint64_t id, uint64_t entry,
                          uint64_t stack, uint64_t argument) {
    (void)context; (void)id; (void)entry; (void)stack; (void)argument; return 1;
}
static int mock_stop_cpu(void *context, uint64_t id) {
    (void)context; (void)id; return 1;
}

int main(void) {
    static const uint64_t page_sizes[] = {
        UINT64_C(4096), UINT64_C(16384), UINT64_C(65536)
    };

    const dak_arch_cpu_ops cpu = {
        DAK_ARCH_HAL_ABI_VERSION, (uint32_t)sizeof(dak_arch_cpu_ops), NULL,
        mock_cpu_id, mock_relax, mock_irq_save, mock_irq_restore, mock_barrier
    };
    dak_arch_memory_ops memory = {
        DAK_ARCH_HAL_ABI_VERSION, (uint32_t)sizeof(dak_arch_memory_ops), NULL,
        page_sizes, sizeof(page_sizes) / sizeof(page_sizes[0]),
        mock_map, mock_unmap, mock_protect, mock_tlb_local, mock_tlb_shootdown
    };
    dak_arch_interrupt_ops interrupts = {
        DAK_ARCH_HAL_ABI_VERSION, (uint32_t)sizeof(dak_arch_interrupt_ops), NULL,
        mock_init_interrupts, mock_vector, mock_vector, mock_vector, mock_ipi
    };
    const dak_arch_timer_ops timer = {
        DAK_ARCH_HAL_ABI_VERSION, (uint32_t)sizeof(dak_arch_timer_ops), NULL,
        mock_read_counter, mock_read_frequency, mock_program_deadline
    };
    const dak_arch_smp_ops smp = {
        DAK_ARCH_HAL_ABI_VERSION, (uint32_t)sizeof(dak_arch_smp_ops), NULL,
        mock_start_cpu, mock_stop_cpu
    };
    dak_arch_hal hal = {
        DAK_ARCH_HAL_ABI_VERSION, (uint32_t)sizeof(dak_arch_hal),
        DAK_CPU_ARCH_AARCH64, DAK_CPU_BYTE_ORDER_LITTLE,
        DAK_ARCH_CAP_MMU | DAK_ARCH_CAP_INTERRUPTS |
        DAK_ARCH_CAP_TIMER | DAK_ARCH_CAP_SMP | DAK_ARCH_CAP_CPU_HOTPLUG,
        &cpu, &memory, &interrupts, &timer, &smp
    };

    assert(dak_arch_hal_validate(&hal) == 1);

    uint64_t current_id = 0U;
    assert(cpu.current_logical_cpu_id(cpu.context, &current_id) == 1);
    assert(current_id == UINT64_C(0x100000002));

    memory.shootdown_tlb = NULL;
    assert(dak_arch_hal_validate(&hal) == 0);
    memory.shootdown_tlb = mock_tlb_shootdown;

    interrupts.send_ipi = NULL;
    assert(dak_arch_hal_validate(&hal) == 0);
    interrupts.send_ipi = mock_ipi;

    memory.supported_page_sizes = NULL;
    assert(dak_arch_hal_validate(&hal) == 0);
    memory.supported_page_sizes = page_sizes;
    static const uint64_t invalid_page_sizes[] = {UINT64_C(4096), UINT64_C(3000)};
    memory.supported_page_sizes = invalid_page_sizes;
    memory.supported_page_size_count = 2U;
    assert(dak_arch_hal_validate(&hal) == 0);
    memory.supported_page_sizes = page_sizes;
    memory.supported_page_size_count = sizeof(page_sizes) / sizeof(page_sizes[0]);

    hal.capabilities |= UINT64_C(1) << 63;
    assert(dak_arch_hal_validate(&hal) == 0);
    hal.capabilities &= ~(UINT64_C(1) << 63);

    hal.abi_version = DAK_ARCH_HAL_ABI_VERSION + 1U;
    assert(dak_arch_hal_validate(&hal) == 0);
    hal.abi_version = DAK_ARCH_HAL_ABI_VERSION;

    hal.architecture = (dak_cpu_architecture)UINT32_C(999);
    assert(dak_arch_hal_validate(&hal) == 0);
    hal.architecture = DAK_CPU_ARCH_AARCH64;

    hal.capabilities = 0U;
    hal.memory = NULL;
    hal.interrupts = NULL;
    hal.timer = NULL;
    hal.smp = NULL;
    assert(dak_arch_hal_validate(&hal) == 1);

    return 0;
}
