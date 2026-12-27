#ifndef PYTYLIKI_FLOW_CONTRACT_H
#define PYTYLIKI_FLOW_CONTRACT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_FLOW_CONTRACT_ABI_VERSION UINT32_C(1)
#define PL_FLOW_CONTRACT_MAX_STAGES 256u
#define PL_FLOW_CONTRACT_NO_STAGE UINT32_MAX
#define PL_FLOW_ERROR_MESSAGE_CAP 160u

enum {
    PL_FLOW_PLAN_DETERMINISTIC = UINT32_C(1) << 0
};

enum {
    PL_FLOW_EFFECT_FILE_READ = UINT64_C(1) << 0,
    PL_FLOW_EFFECT_FILE_WRITE = UINT64_C(1) << 1,
    PL_FLOW_EFFECT_PROCESS = UINT64_C(1) << 2,
    PL_FLOW_EFFECT_CLOCK = UINT64_C(1) << 3,
    PL_FLOW_EFFECT_NETWORK = UINT64_C(1) << 4,
    PL_FLOW_EFFECT_DEVICE_READ = UINT64_C(1) << 5,
    PL_FLOW_EFFECT_DEVICE_WRITE = UINT64_C(1) << 6,
    PL_FLOW_EFFECT_RANDOM = UINT64_C(1) << 7
};

#define PL_FLOW_EFFECT_ALL (PL_FLOW_EFFECT_FILE_READ | PL_FLOW_EFFECT_FILE_WRITE | \
                            PL_FLOW_EFFECT_PROCESS | PL_FLOW_EFFECT_CLOCK | \
                            PL_FLOW_EFFECT_NETWORK | PL_FLOW_EFFECT_DEVICE_READ | \
                            PL_FLOW_EFFECT_DEVICE_WRITE | PL_FLOW_EFFECT_RANDOM)

typedef enum {
    PL_FLOW_OK = 0,
    PL_FLOW_INVALID_ARGUMENT = 1,
    PL_FLOW_UNSUPPORTED_ABI = 2,
    PL_FLOW_LIMIT_EXCEEDED = 3,
    PL_FLOW_INVALID_STAGE = 4,
    PL_FLOW_INVALID_EDGE = 5,
    PL_FLOW_TYPE_MISMATCH = 6,
    PL_FLOW_OWNERSHIP_MISMATCH = 7,
    PL_FLOW_EFFECT_NOT_DECLARED = 8,
    PL_FLOW_CAPABILITY_DENIED = 9,
    PL_FLOW_NONDETERMINISTIC_EFFECT = 10,
    PL_FLOW_INVALID_FOLD = 11,
    PL_FLOW_BUDGET_EXCEEDED = 12,
    PL_FLOW_UNREACHABLE_STAGE = 13
} pl_flow_status;

typedef enum {
    PL_FLOW_STAGE_SOURCE = 1,
    PL_FLOW_STAGE_TRANSFORM = 2,
    PL_FLOW_STAGE_GATE = 3,
    PL_FLOW_STAGE_FOLD = 4,
    PL_FLOW_STAGE_RECOVER = 5,
    PL_FLOW_STAGE_SINK = 6,
    PL_FLOW_STAGE_SEAL = 7
} pl_flow_stage_kind;

typedef enum {
    PL_FLOW_TYPE_NONE = 0,
    PL_FLOW_TYPE_BOOL = 1,
    PL_FLOW_TYPE_I64 = 2,
    PL_FLOW_TYPE_F64 = 3,
    PL_FLOW_TYPE_BYTES = 4,
    PL_FLOW_TYPE_STREAM = 5,
    PL_FLOW_TYPE_RESULT = 6,
    PL_FLOW_TYPE_PCM_F32 = 7,
    PL_FLOW_TYPE_HANDLE = 8
} pl_flow_value_type;

typedef enum {
    PL_FLOW_OWNERSHIP_NONE = 0,
    PL_FLOW_OWNERSHIP_HELD = 1,
    PL_FLOW_OWNERSHIP_LENT = 2,
    PL_FLOW_OWNERSHIP_STONE = 3,
    PL_FLOW_OWNERSHIP_FLUX = 4
} pl_flow_ownership;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t stage_id;
    uint32_t kind;
    uint32_t input_type;
    uint32_t output_type;
    uint32_t input_ownership;
    uint32_t output_ownership;
    uint32_t next_stage;
    uint32_t alternate_stage;
    uint64_t required_effects;
    uint64_t max_iterations;
    uint64_t memory_bytes;
    uint64_t source_offset;
    uint64_t source_length;
    uint64_t reserved;
} pl_flow_stage_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t stage_count;
    uint32_t entry_stage;
    uint32_t flags;
    uint32_t reserved32;
    uint64_t declared_effects;
    uint64_t granted_effects;
    uint64_t max_steps;
    uint64_t max_memory_bytes;
    const pl_flow_stage_v1 *stages;
    uint64_t reserved64;
} pl_flow_plan_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t status;
    uint32_t stage_index;
    uint64_t source_offset;
    char message[PL_FLOW_ERROR_MESSAGE_CAP];
} pl_flow_error_v1;

/* Initializes a caller-owned diagnostic record. */
void pl_flow_error_init(pl_flow_error_v1 *error);

/* Validates structure and declared contracts only. It never executes a stage. */
int32_t pl_flow_contract_validate(const pl_flow_plan_v1 *plan,
                                  pl_flow_error_v1 *error);

const char *pl_flow_status_string(pl_flow_status status);

#ifdef __cplusplus
}
#endif

#endif
