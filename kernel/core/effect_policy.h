#ifndef DAK_EFFECT_POLICY_H
#define DAK_EFFECT_POLICY_H

#include "capability_ledger.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_EFFECT_POLICY_ABI 1u

/* Concrete runtime operations; these are narrower than Reaper's coarse
 * source-level effects. Every protected host call must select one operation. */
typedef enum dak_effect_operation {
    DAK_EFFECT_CONSOLE_READ = 1,
    DAK_EFFECT_CONSOLE_WRITE,
    DAK_EFFECT_FILESYSTEM_READ,
    DAK_EFFECT_FILESYSTEM_WRITE,
    DAK_EFFECT_FILESYSTEM_METADATA,
    DAK_EFFECT_NETWORK_RECEIVE,
    DAK_EFFECT_NETWORK_SEND,
    DAK_EFFECT_CLOCK_READ,
    DAK_EFFECT_PROCESS_SPAWN,
    DAK_EFFECT_NATIVE_INVOKE,
    DAK_EFFECT_DEVICE_READ,
    DAK_EFFECT_DEVICE_WRITE,
    DAK_EFFECT_MEMORY_ALLOCATE,
    DAK_EFFECT_MEMORY_RELEASE,
    DAK_EFFECT_SYNCHRONIZE,
    DAK_EFFECT_UNSAFE_CONTROL
} dak_effect_operation;

typedef struct dak_effect_requirement {
    const char *operation_name;
    uint32_t resource_type;
    uint64_t required_rights;
} dak_effect_requirement;

/* Lookup is pure and side-effect free. */
dak_capability_status dak_effect_requirement_for(
    dak_effect_operation operation,
    dak_effect_requirement *out_requirement
);

/* This is the native admission point. A successful call returns a reservation
 * ticket that the host must commit or abort after the operation completes. */
dak_capability_status dak_effect_reserve(
    dak_capability_ledger *ledger,
    dak_capability_handle capability,
    dak_capability_principal caller,
    dak_effect_operation operation,
    uint64_t object_id,
    uint64_t object_generation,
    uint64_t range_begin,
    uint64_t range_bytes,
    uint64_t sequence,
    uint64_t now,
    dak_capability_ticket *out_ticket
);

dak_capability_status dak_effect_commit(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller,
    uint64_t actual_bytes
);

dak_capability_status dak_effect_abort(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller
);

#ifdef __cplusplus
}
#endif
#endif
