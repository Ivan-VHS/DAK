#ifndef DAK_BAV_KERNEL_BROKER_H
#define DAK_BAV_KERNEL_BROKER_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#include "firewall_control.h"
#include "firewall_system.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BAV_KERNEL_BROKER_ABI 1u
#define DAK_BAV_KERNEL_BROKER_MAX_PROCESSES 16u

typedef enum dak_bav_broker_status {
    DAK_BAV_BROKER_OK = 0,
    DAK_BAV_BROKER_INVALID_ARGUMENT = -1,
    DAK_BAV_BROKER_NOT_READY = -2,
    DAK_BAV_BROKER_CAPACITY = -3,
    DAK_BAV_BROKER_UNAUTHORIZED = -4,
    DAK_BAV_BROKER_STALE_HANDLE = -5,
    DAK_BAV_BROKER_LEDGER_FAILURE = -6
} dak_bav_broker_status;

/*
 * Opaque process-owned reference. It is not a Capability Ledger handle and
 * cannot be used outside this broker. The owner identity is checked on every
 * operation; the ledger handle remains private kernel metadata.
 */
typedef struct dak_bav_process_handle {
    uint32_t slot;
    uint32_t generation;
    uint64_t owner_id;
    uint64_t owner_generation;
} dak_bav_process_handle;

typedef struct dak_bav_broker_entry {
    dak_capability_principal owner;
    dak_capability_handle capability;
    dak_net_firewall_control control;
    uint32_t generation;
    uint32_t active;
} dak_bav_broker_entry;

typedef struct dak_bav_kernel_broker {
    atomic_flag lock;
    dak_capability_ledger *ledger;
    dak_capability_principal authority;
    uint32_t initialized;
    uint32_t reserved;
    dak_bav_broker_entry entries[DAK_BAV_KERNEL_BROKER_MAX_PROCESSES];
} dak_bav_kernel_broker;

/*
 * Kernel boot initializes the broker after the firewall singleton and the
 * Capability Ledger. Calls are process-context only; IRQ/NMI use is forbidden.
 */
dak_bav_broker_status dak_bav_broker_init(
    dak_bav_kernel_broker *broker,
    dak_capability_ledger *ledger,
    dak_capability_principal kernel_authority,
    uint64_t monotonic_now
);

/*
 * The process principal must be resolved by a kernel-owned process manager.
 * Do not construct it from syscall arguments, BAV messages or user memory.
 */
dak_bav_broker_status dak_bav_broker_bind_process(
    dak_bav_kernel_broker *broker,
    dak_capability_principal authenticated_process,
    uint64_t operation_quota,
    uint64_t expires_at,
    uint64_t monotonic_now,
    dak_bav_process_handle *out_handle
);

dak_bav_broker_status dak_bav_broker_add_firewall_rule(
    dak_bav_kernel_broker *broker,
    dak_bav_process_handle process_handle,
    dak_capability_principal authenticated_caller,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t monotonic_now
);

dak_bav_broker_status dak_bav_broker_remove_firewall_rule(
    dak_bav_kernel_broker *broker,
    dak_bav_process_handle process_handle,
    dak_capability_principal authenticated_caller,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t monotonic_now
);

dak_bav_broker_status dak_bav_broker_revoke_process(
    dak_bav_kernel_broker *broker,
    dak_capability_principal authenticated_process,
    uint64_t monotonic_now
);

const char *dak_bav_broker_status_name(dak_bav_broker_status status);

#ifdef __cplusplus
}
#endif

#endif
