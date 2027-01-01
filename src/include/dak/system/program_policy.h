#ifndef DAK_SYSTEM_PROGRAM_POLICY_H
#define DAK_SYSTEM_PROGRAM_POLICY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    DAK_SYSTEM_PROGRAM_ABI_V1 = 1u,
    DAK_SYSTEM_PROGRAM_COUNT = 563u,
    DAK_SYSTEM_PROGRAM_MAX_PAYLOAD_BYTES = 65536u
};

enum dak_system_program_action {
    DAK_SYSTEM_PROGRAM_INSPECT = 1u,
    DAK_SYSTEM_PROGRAM_VALIDATE = 2u,
    DAK_SYSTEM_PROGRAM_PREPARE = 3u,
    DAK_SYSTEM_PROGRAM_APPLY = 4u
};

enum dak_system_program_effect {
    DAK_SYSTEM_PROGRAM_EFFECT_READ_ONLY = 1u,
    DAK_SYSTEM_PROGRAM_EFFECT_MUTATION = 2u,
    DAK_SYSTEM_PROGRAM_EFFECT_PRIVILEGED = 3u,
    DAK_SYSTEM_PROGRAM_EFFECT_DEVICE = 4u,
    DAK_SYSTEM_PROGRAM_EFFECT_POWER = 5u
};

enum dak_system_program_flags {
    DAK_SYSTEM_PROGRAM_FLAG_DRY_RUN = 1u << 0,
    DAK_SYSTEM_PROGRAM_FLAG_OPERATOR_CONSENT = 1u << 1,
    DAK_SYSTEM_PROGRAM_FLAG_ELEVATED_CONSENT = 1u << 2
};

enum dak_system_program_capability {
    DAK_SYSTEM_PROGRAM_CAP_OBSERVE = UINT64_C(1) << 0,
    DAK_SYSTEM_PROGRAM_CAP_MANAGE = UINT64_C(1) << 1,
    DAK_SYSTEM_PROGRAM_CAP_ADMIN = UINT64_C(1) << 2,
    DAK_SYSTEM_PROGRAM_CAP_DEVICE = UINT64_C(1) << 3,
    DAK_SYSTEM_PROGRAM_CAP_POWER = UINT64_C(1) << 4
};

typedef struct dak_system_program_descriptor_v1 {
    uint32_t abi_version;
    uint32_t program_id;
    uint32_t effect_class;
    uint32_t maximum_payload_bytes;
    uint64_t read_capability_mask;
    uint64_t manage_capability_mask;
} dak_system_program_descriptor_v1;

typedef struct dak_system_program_request_v1 {
    uint32_t abi_version;
    uint32_t program_id;
    uint32_t principal_id;
    uint32_t principal_generation;
    uint32_t action;
    uint32_t flags;
    uint32_t payload_bytes;
    uint32_t reserved;
    uint64_t sequence;
} dak_system_program_request_v1;

typedef enum dak_system_program_decision_v1 {
    DAK_SYSTEM_PROGRAM_DENY_INVALID = 0,
    DAK_SYSTEM_PROGRAM_DENY_ABI = 1,
    DAK_SYSTEM_PROGRAM_DENY_ID = 2,
    DAK_SYSTEM_PROGRAM_DENY_PRINCIPAL = 3,
    DAK_SYSTEM_PROGRAM_DENY_SEQUENCE = 4,
    DAK_SYSTEM_PROGRAM_DENY_PAYLOAD = 5,
    DAK_SYSTEM_PROGRAM_DENY_ACTION = 6,
    DAK_SYSTEM_PROGRAM_DENY_FLAGS = 7,
    DAK_SYSTEM_PROGRAM_DENY_CAPABILITY = 8,
    DAK_SYSTEM_PROGRAM_DENY_READ_ONLY_EFFECT = 9,
    DAK_SYSTEM_PROGRAM_NEEDS_OPERATOR_CONSENT = 10,
    DAK_SYSTEM_PROGRAM_NEEDS_ELEVATED_CONSENT = 11,
    DAK_SYSTEM_PROGRAM_POLICY_ALLOWED = 12,
    DAK_SYSTEM_PROGRAM_PLAN_READY = 13,
    DAK_SYSTEM_PROGRAM_NATIVE_PROVIDER_REQUIRED = 14,
    DAK_SYSTEM_PROGRAM_PROVIDER_DISPATCH_READY = 15
} dak_system_program_decision_v1;

/*
 * Deterministic, allocation-free pre-dispatch check for a trusted descriptor.
 * PROVIDER_DISPATCH_READY is a decision only: this function never dispatches,
 * opens a device, runs a command, changes a mount or mutates host state.
 */
dak_system_program_decision_v1 dak_system_program_decide_v1(
    const dak_system_program_descriptor_v1 *descriptor,
    const dak_system_program_request_v1 *request,
    uint64_t granted_capability_mask,
    uint64_t previous_sequence,
    bool native_provider_registered);

#ifdef __cplusplus
}
#endif

#endif
