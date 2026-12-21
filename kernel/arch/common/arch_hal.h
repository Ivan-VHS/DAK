#ifndef DAK_ARCH_COMMON_ARCH_HAL_H
#define DAK_ARCH_COMMON_ARCH_HAL_H

#include "cpu_model.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ARCH_HAL_ABI_VERSION UINT32_C(1)

#define DAK_ARCH_CAP_MMU            (UINT64_C(1) << 0)
#define DAK_ARCH_CAP_INTERRUPTS     (UINT64_C(1) << 1)
#define DAK_ARCH_CAP_TIMER          (UINT64_C(1) << 2)
#define DAK_ARCH_CAP_SMP            (UINT64_C(1) << 3)
#define DAK_ARCH_CAP_USER_MODE      (UINT64_C(1) << 4)
#define DAK_ARCH_CAP_CACHE_MAINT    (UINT64_C(1) << 5)
#define DAK_ARCH_CAP_ATOMICS        (UINT64_C(1) << 6)
#define DAK_ARCH_CAP_CPU_HOTPLUG    (UINT64_C(1) << 7)

#define DAK_ARCH_CAP_KNOWN_MASK \
    (DAK_ARCH_CAP_MMU | DAK_ARCH_CAP_INTERRUPTS | DAK_ARCH_CAP_TIMER | \
     DAK_ARCH_CAP_SMP | DAK_ARCH_CAP_USER_MODE | DAK_ARCH_CAP_CACHE_MAINT | \
     DAK_ARCH_CAP_ATOMICS | DAK_ARCH_CAP_CPU_HOTPLUG)

typedef enum {
    DAK_ARCH_MEMORY_ORDER_RELAXED = 0,
    DAK_ARCH_MEMORY_ORDER_ACQUIRE = 1,
    DAK_ARCH_MEMORY_ORDER_RELEASE = 2,
    DAK_ARCH_MEMORY_ORDER_ACQ_REL = 3,
    DAK_ARCH_MEMORY_ORDER_SEQ_CST = 4
} dak_arch_memory_order;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;

    int (*current_logical_cpu_id)(void *context, uint64_t *out_id);
    void (*cpu_relax)(void *context);
    uint64_t (*interrupt_save_disable)(void *context);
    void (*interrupt_restore)(void *context, uint64_t saved_state);
    void (*memory_barrier)(void *context, dak_arch_memory_order order);
} dak_arch_cpu_ops;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;

    const uint64_t *supported_page_sizes;
    size_t supported_page_size_count;

    int (*map_range)(
        void *context,
        uint64_t virtual_address,
        uint64_t physical_address,
        uint64_t byte_count,
        uint64_t flags
    );
    int (*unmap_range)(
        void *context,
        uint64_t virtual_address,
        uint64_t byte_count
    );
    int (*protect_range)(
        void *context,
        uint64_t virtual_address,
        uint64_t byte_count,
        uint64_t flags
    );
    int (*invalidate_local_tlb)(
        void *context,
        uint64_t virtual_address,
        uint64_t byte_count
    );
    int (*shootdown_tlb)(
        void *context,
        const uint64_t *logical_cpu_ids,
        size_t cpu_count,
        uint64_t virtual_address,
        uint64_t byte_count
    );
} dak_arch_memory_ops;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;

    int (*initialize)(void *context);
    int (*mask)(void *context, uint32_t vector);
    int (*unmask)(void *context, uint32_t vector);
    int (*acknowledge)(void *context, uint32_t vector);
    int (*send_ipi)(void *context, uint64_t logical_cpu_id, uint32_t vector);
} dak_arch_interrupt_ops;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;

    int (*read_counter)(void *context, uint64_t *out_counter);
    int (*read_frequency_hz)(void *context, uint64_t *out_frequency_hz);
    int (*program_deadline)(void *context, uint64_t deadline);
} dak_arch_timer_ops;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;

    int (*start_cpu)(
        void *context,
        uint64_t hardware_cpu_id,
        uint64_t entry_address,
        uint64_t stack_address,
        uint64_t argument
    );
    int (*request_stop_cpu)(void *context, uint64_t hardware_cpu_id);
} dak_arch_smp_ops;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    dak_cpu_architecture architecture;
    dak_cpu_byte_order byte_order;
    uint64_t capabilities;

    const dak_arch_cpu_ops *cpu;
    const dak_arch_memory_ops *memory;
    const dak_arch_interrupt_ops *interrupts;
    const dak_arch_timer_ops *timer;
    const dak_arch_smp_ops *smp;
} dak_arch_hal;

/*
 * Validates structure versions, required callbacks and page-size metadata.
 * Optional capability groups may be absent during early bring-up. A set
 * capability is a promise that its complete required operation group exists.
 */
int dak_arch_hal_validate(const dak_arch_hal *hal);

#ifdef __cplusplus
}
#endif

#endif
