#ifndef PYTYLIKI_PULSE_CONTRACT_H
#define PYTYLIKI_PULSE_CONTRACT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_PULSE_ABI_VERSION UINT32_C(1)
#define PL_PULSE_MAX_OPERATIONS 256u
#define PL_PULSE_MAX_GRANTS 128u
#define PL_PULSE_MAX_STEPS UINT64_C(1000000)
#define PL_PULSE_MAX_MEMORY_BYTES UINT64_C(67108864)
#define PL_PULSE_MAX_QUEUE_ITEMS UINT32_C(65536)
#define PL_PULSE_ERROR_MESSAGE_CAP 160u

typedef enum {
    PL_PULSE_OK = 0,
    PL_PULSE_INVALID_ARGUMENT = 1,
    PL_PULSE_UNSUPPORTED_ABI = 2,
    PL_PULSE_LIMIT_EXCEEDED = 3,
    PL_PULSE_UNKNOWN_EFFECT = 4,
    PL_PULSE_EFFECT_NOT_DECLARED = 5,
    PL_PULSE_CAPABILITY_DENIED = 6,
    PL_PULSE_INVALID_CONTEXT = 7,
    PL_PULSE_INVALID_TARGET = 8,
    PL_PULSE_RT_UNSAFE_EFFECT = 9,
    PL_PULSE_INVALID_OPERATION = 10,
    PL_PULSE_SCOPE_MISMATCH = 11,
    PL_PULSE_RANGE_DENIED = 12,
    PL_PULSE_PHYSICAL_ACCESS_DENIED = 13
} pl_pulse_status;

typedef enum {
    PL_PULSE_CONTEXT_CONTROL = 1,
    PL_PULSE_CONTEXT_WORKER = 2,
    PL_PULSE_CONTEXT_AUDIO_RT = 3,
    PL_PULSE_CONTEXT_DRIVER = 4,
    PL_PULSE_CONTEXT_INSPECTION = 5
} pl_pulse_context;

typedef enum {
    PL_PULSE_TARGET_OFFLINE = 1,
    PL_PULSE_TARGET_VIRTUAL = 2,
    PL_PULSE_TARGET_INSPECTION_ONLY = 3,
    PL_PULSE_TARGET_PHYSICAL = 4
} pl_pulse_target_kind;

enum {
    PL_PULSE_EFFECT_FILE_READ = UINT64_C(1) << 0,
    PL_PULSE_EFFECT_FILE_WRITE = UINT64_C(1) << 1,
    PL_PULSE_EFFECT_PROCESS = UINT64_C(1) << 2,
    PL_PULSE_EFFECT_CLOCK = UINT64_C(1) << 3,
    PL_PULSE_EFFECT_NETWORK = UINT64_C(1) << 4,
    PL_PULSE_EFFECT_DEVICE_READ = UINT64_C(1) << 5,
    PL_PULSE_EFFECT_DEVICE_WRITE = UINT64_C(1) << 6,
    PL_PULSE_EFFECT_ALLOCATE = UINT64_C(1) << 7,
    PL_PULSE_EFFECT_LOCK = UINT64_C(1) << 8,
    PL_PULSE_EFFECT_BLOCK = UINT64_C(1) << 9,
    PL_PULSE_EFFECT_SYSCALL = UINT64_C(1) << 10,
    PL_PULSE_EFFECT_LOG = UINT64_C(1) << 11,
    PL_PULSE_EFFECT_AUDIO_BUFFER_READ = UINT64_C(1) << 12,
    PL_PULSE_EFFECT_AUDIO_BUFFER_WRITE = UINT64_C(1) << 13,
    PL_PULSE_EFFECT_DSP_KERNEL = UINT64_C(1) << 14,
    PL_PULSE_EFFECT_ATOMIC_STATE = UINT64_C(1) << 15,
    PL_PULSE_EFFECT_BOUNDED_QUEUE = UINT64_C(1) << 16,
    PL_PULSE_EFFECT_RANDOM = UINT64_C(1) << 17
};

#define PL_PULSE_EFFECT_ALL ((UINT64_C(1) << 18) - UINT64_C(1))
#define PL_PULSE_EFFECT_AUDIO_RT_SAFE (PL_PULSE_EFFECT_AUDIO_BUFFER_READ | \
                                       PL_PULSE_EFFECT_AUDIO_BUFFER_WRITE | \
                                       PL_PULSE_EFFECT_DSP_KERNEL | \
                                       PL_PULSE_EFFECT_ATOMIC_STATE | \
                                       PL_PULSE_EFFECT_BOUNDED_QUEUE)

typedef enum {
    PL_PULSE_OP_READ_IDENTITY = 1,
    PL_PULSE_OP_READ_STATUS = 2,
    PL_PULSE_OP_READ_TELEMETRY = 3,
    PL_PULSE_OP_INSPECT_PACKAGE = 4,
    PL_PULSE_OP_WRITE_VIRTUAL_PARAMETER = 5,
    PL_PULSE_OP_RT_PROCESS_BUFFER = 16,
    PL_PULSE_OP_RT_SET_PARAMETER = 17,
    PL_PULSE_OP_RT_RAMP_PARAMETER = 18,
    PL_PULSE_OP_RT_BYPASS_NODE = 19,
    PL_PULSE_OP_RT_SWITCH_PREPARED_GRAPH = 20,
    PL_PULSE_OP_RT_READ_ATOMIC_STATE = 21,
    PL_PULSE_OP_RT_PUBLISH_STATUS = 22
} pl_pulse_operation_kind;

enum {
    PL_PULSE_ACCESS_READ = UINT32_C(1) << 0,
    PL_PULSE_ACCESS_WRITE = UINT32_C(1) << 1
};

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t operation_kind;
    uint32_t access_flags;
    uint64_t target_id;
    uint32_t parameter_id;
    uint32_t max_calls;
    int64_t min_value;
    int64_t max_value;
    uint64_t reserved;
} pl_pulse_grant_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t operation_id;
    uint32_t operation_kind;
    uint64_t target_id;
    uint32_t parameter_id;
    uint32_t call_count;
    int64_t min_value;
    int64_t max_value;
    uint64_t required_effects;
    uint64_t reserved;
} pl_pulse_operation_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t context;
    uint32_t target_kind;
    uint32_t flags;
    uint32_t operation_count;
    uint32_t grant_count;
    uint32_t max_queue_items;
    uint64_t declared_effects;
    uint64_t granted_effects;
    uint64_t max_steps;
    uint64_t max_memory_bytes;
    const pl_pulse_operation_v1 *operations;
    const pl_pulse_grant_v1 *grants;
    uint64_t reserved;
} pl_pulse_plan_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t status;
    uint32_t operation_index;
    uint64_t reserved;
    char message[PL_PULSE_ERROR_MESSAGE_CAP];
} pl_pulse_error_v1;

void pl_pulse_error_init(pl_pulse_error_v1 *error);

/* Validates a bounded Pulse plan descriptor. No operation is executed and no
 * caller-owned pointer is retained. */
int32_t pl_pulse_plan_validate(const pl_pulse_plan_v1 *plan,
                               pl_pulse_error_v1 *error);

const char *pl_pulse_status_string(pl_pulse_status status);

#ifdef __cplusplus
}
#endif

#endif
