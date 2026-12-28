#ifndef DAK_KERNEL_SYSTEM_H
#define DAK_KERNEL_SYSTEM_H
#include <stddef.h>
#include <stdint.h>
#include "registry.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum dak_kernel_system_core_id {
    DAK_SYSTEM_CORE_PLATFORM=1, DAK_SYSTEM_CORE_EXECUTION_TRUST=2,
    DAK_SYSTEM_CORE_DEVICE_IO=3
} dak_kernel_system_core_id;
typedef enum dak_kernel_system_status {
    DAK_KERNEL_SYSTEM_OK=0, DAK_KERNEL_SYSTEM_INVALID_ARGUMENT=-1,
    DAK_KERNEL_SYSTEM_INVALID_CORE=-2, DAK_KERNEL_SYSTEM_INVALID_SUBSYSTEM=-3,
    DAK_KERNEL_SYSTEM_DEPENDENCY_NOT_READY=-4, DAK_KERNEL_SYSTEM_INVALID_TRANSITION=-5,
    DAK_KERNEL_SYSTEM_REGISTRY_CORRUPT=-6
} dak_kernel_system_status;
typedef struct dak_kernel_system_core_snapshot {
    dak_kernel_system_core_id core_id;
    const char *name;
    dak_kernel_subsystem_state state;
    size_t subsystem_count, declared_count, starting_count, ready_count, degraded_count, failed_count;
} dak_kernel_system_core_snapshot;
typedef enum dak_kernel_system_product_state {
    DAK_KERNEL_SYSTEM_PRODUCT_READY = 1,
    DAK_KERNEL_SYSTEM_PRODUCT_DEGRADED = 2,
    DAK_KERNEL_SYSTEM_PRODUCT_BLOCKED = 3
} dak_kernel_system_product_state;

#define DAK_KERNEL_SYSTEM_PRODUCT_ABI 1u

typedef struct dak_kernel_system_product_snapshot {
    uint32_t struct_size;
    uint32_t version;
    uint32_t subsystem_count;
    uint32_t declared_count;
    uint32_t starting_count;
    uint32_t ready_count;
    uint32_t degraded_count;
    uint32_t failed_count;
    uint32_t product_gate;
    uint32_t product_state;
    uint64_t unavailable_mask;
    uint64_t failed_mask;
} dak_kernel_system_product_snapshot;

typedef struct dak_kernel_system { dak_kernel_subsystem_registry subsystems; } dak_kernel_system;
void dak_kernel_system_init(dak_kernel_system *system);
dak_kernel_system_core_id dak_kernel_system_core_for_subsystem(uint16_t subsystem_id);
dak_kernel_system_status dak_kernel_system_transition(dak_kernel_system *system,uint16_t subsystem_id,dak_kernel_subsystem_state next_state);
dak_kernel_system_status dak_kernel_system_mark_ready(dak_kernel_system *system,uint16_t subsystem_id);
dak_kernel_system_status dak_kernel_system_subsystem_state(const dak_kernel_system *system,uint16_t subsystem_id,dak_kernel_subsystem_state *state);
dak_kernel_system_status dak_kernel_system_core_snapshot_get(const dak_kernel_system *system,dak_kernel_system_core_id core_id,dak_kernel_system_core_snapshot *snapshot);
/*
 * P = product(ready_i), i=1..55; only READY contributes one.
 * FAILED blocks the single application; other incomplete states degrade it.
 */
dak_kernel_system_status dak_kernel_system_product_snapshot_get(
    const dak_kernel_system *system,
    dak_kernel_system_product_snapshot *snapshot
);
const char *dak_kernel_system_product_state_name(uint32_t state);

#ifdef __cplusplus
}
#endif
#endif
