#ifndef PYTYLIKI_VHS_IR_VERIFY_H
#define PYTYLIKI_VHS_IR_VERIFY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_VHS_IR_ABI_VERSION 1u
#define PL_VHS_IR_MAX_TYPES 64u
#define PL_VHS_IR_MAX_VALUES 4096u
#define PL_VHS_IR_MAX_BLOCKS 256u
#define PL_VHS_IR_MAX_INSTRUCTIONS 4096u
#define PL_VHS_IR_ID_INVALID UINT32_MAX
#define PL_VHS_IR_NAME_CAP 64u
#define PL_VHS_IR_DIAGNOSTIC_CAP 192u

typedef enum {
    PL_VHS_IR_OK = 0,
    PL_VHS_IR_INVALID_ARGUMENT = 1,
    PL_VHS_IR_UNSUPPORTED_ABI = 2,
    PL_VHS_IR_LIMIT_EXCEEDED = 3,
    PL_VHS_IR_DUPLICATE_ID = 4,
    PL_VHS_IR_UNKNOWN_TYPE = 5,
    PL_VHS_IR_TYPE_MISMATCH = 6,
    PL_VHS_IR_INVALID_OWNERSHIP = 7,
    PL_VHS_IR_INVALID_DEFINITION = 8,
    PL_VHS_IR_INVALID_OPCODE = 9,
    PL_VHS_IR_INVALID_EFFECT = 10,
    PL_VHS_IR_INVALID_SOURCE_SPAN = 11,
    PL_VHS_IR_INVALID_CONTROL_FLOW = 12,
    PL_VHS_IR_UNREACHABLE_BLOCK = 13,
    PL_VHS_IR_BUDGET_EXCEEDED = 14,
    PL_VHS_IR_INVALID_TARGET = 15
} pl_vhs_ir_status;

typedef enum {
    PL_VHS_IR_TYPE_UNIT = 1,
    PL_VHS_IR_TYPE_I64 = 2,
    PL_VHS_IR_TYPE_BOOL = 3,
    PL_VHS_IR_TYPE_TEXT = 4,
    PL_VHS_IR_TYPE_OPAQUE_FOREIGN = 5
} pl_vhs_ir_type_kind;

typedef enum {
    PL_VHS_IR_OWNERSHIP_BORROWED = 1,
    PL_VHS_IR_OWNERSHIP_OWNED = 2,
    PL_VHS_IR_OWNERSHIP_SHARED_READ = 3,
    PL_VHS_IR_OWNERSHIP_TRANSFERRED = 4,
    PL_VHS_IR_OWNERSHIP_TARGET_DEFINED = 5
} pl_vhs_ir_ownership;

typedef enum {
    PL_VHS_IR_OP_CONST_I64 = 1,
    PL_VHS_IR_OP_CONST_BOOL = 2,
    PL_VHS_IR_OP_CONST_TEXT = 3,
    PL_VHS_IR_OP_COPY = 4,
    PL_VHS_IR_OP_ADD_I64_CHECKED = 5,
    PL_VHS_IR_OP_SUB_I64_CHECKED = 6,
    PL_VHS_IR_OP_MUL_I64_CHECKED = 7,
    PL_VHS_IR_OP_DIV_I64_CHECKED = 8,
    PL_VHS_IR_OP_EMIT = 9
} pl_vhs_ir_opcode;

typedef enum {
    PL_VHS_IR_TERM_JUMP = 1,
    PL_VHS_IR_TERM_BRANCH = 2,
    PL_VHS_IR_TERM_RETURN = 3,
    PL_VHS_IR_TERM_THROW = 4,
    PL_VHS_IR_TERM_UNREACHABLE = 5
} pl_vhs_ir_terminator_kind;

enum {
    PL_VHS_IR_EFFECT_IO = UINT64_C(1) << 0,
    PL_VHS_IR_EFFECT_PANIC = UINT64_C(1) << 1,
    PL_VHS_IR_EFFECT_FILE_READ = UINT64_C(1) << 2,
    PL_VHS_IR_EFFECT_FILE_WRITE = UINT64_C(1) << 3,
    PL_VHS_IR_EFFECT_PROCESS = UINT64_C(1) << 4,
    PL_VHS_IR_EFFECT_NETWORK = UINT64_C(1) << 5,
    PL_VHS_IR_EFFECT_CLOCK = UINT64_C(1) << 6,
    PL_VHS_IR_EFFECT_DEVICE = UINT64_C(1) << 7,
    PL_VHS_IR_EFFECT_UNSAFE = UINT64_C(1) << 8,
    PL_VHS_IR_EFFECT_ALLOC = UINT64_C(1) << 9,
    PL_VHS_IR_EFFECT_RANDOM = UINT64_C(1) << 10,
    PL_VHS_IR_EFFECT_AUDIO = UINT64_C(1) << 11
};

#define PL_VHS_IR_KNOWN_EFFECTS (PL_VHS_IR_EFFECT_IO | PL_VHS_IR_EFFECT_PANIC | \
    PL_VHS_IR_EFFECT_FILE_READ | PL_VHS_IR_EFFECT_FILE_WRITE | \
    PL_VHS_IR_EFFECT_PROCESS | PL_VHS_IR_EFFECT_NETWORK | \
    PL_VHS_IR_EFFECT_CLOCK | PL_VHS_IR_EFFECT_DEVICE | \
    PL_VHS_IR_EFFECT_UNSAFE | PL_VHS_IR_EFFECT_ALLOC | \
    PL_VHS_IR_EFFECT_RANDOM | PL_VHS_IR_EFFECT_AUDIO)

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t id;
    uint32_t kind;
    uint32_t bit_width;
    uint32_t flags;
} pl_vhs_ir_type_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t id;
    uint32_t type_id;
    uint32_t ownership;
    uint32_t definition_block_id;
    uint32_t definition_index;
    uint32_t reserved;
} pl_vhs_ir_value_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t id;
    uint32_t opcode;
    uint32_t result_value_id;
    uint32_t operand_count;
    uint32_t operand_value_ids[2];
    uint32_t bool_immediate;
    int64_t i64_immediate;
    uint64_t effects;
    uint64_t source_start_byte;
    uint64_t source_end_byte;
} pl_vhs_ir_instruction_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t kind;
    uint32_t operand_count;
    uint32_t operand_value_ids[1];
    uint32_t successor_count;
    uint32_t successor_block_ids[2];
    uint64_t effects;
    uint64_t source_start_byte;
    uint64_t source_end_byte;
} pl_vhs_ir_terminator_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t id;
    uint32_t instruction_start;
    uint32_t instruction_count;
    pl_vhs_ir_terminator_v1 terminator;
} pl_vhs_ir_block_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const char *module_id;
    const char *source_id;
    uint64_t source_bytes;
    const pl_vhs_ir_type_v1 *types;
    uint32_t type_count;
    const pl_vhs_ir_value_v1 *values;
    uint32_t value_count;
    const pl_vhs_ir_block_v1 *blocks;
    uint32_t block_count;
    const pl_vhs_ir_instruction_v1 *instructions;
    uint32_t instruction_count;
    uint64_t declared_effects;
    const char *target_architecture;
    const char *target_abi;
    const char *calling_convention;
    uint32_t entry_block_id;
    uint64_t memory_budget_bytes;
    uint64_t step_budget;
    uint64_t recursion_budget;
    uint64_t wall_time_budget_ms;
} pl_vhs_ir_module_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t status;
    uint32_t item_index;
    uint64_t source_byte_offset;
    char message[PL_VHS_IR_DIAGNOSTIC_CAP];
} pl_vhs_ir_diagnostic_v1;

pl_vhs_ir_status pl_vhs_ir_verify_v1(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic
);

const char *pl_vhs_ir_status_name(pl_vhs_ir_status status);

#ifdef __cplusplus
}
#endif

#endif
