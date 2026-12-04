#ifndef DAK_DABI64_PROGRAM_H
#define DAK_DABI64_PROGRAM_H

#include "dak/reaper/dabi64.h"
#include "reaper/ir.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DABI_PROGRAM_NO_SLOT DAK_DABI64_NO_SLOT
#define DAK_DABI_PROGRAM_MAX_SLOTS 65536u

typedef enum {
    DAK_DABI_OP_INVALID = 0,
    DAK_DABI_OP_CONST_I64,
    DAK_DABI_OP_ADD_I64,
    DAK_DABI_OP_SUB_I64,
    DAK_DABI_OP_MUL_I64,
    DAK_DABI_OP_DIV_I64,
    DAK_DABI_OP_CONST_STRING,
    DAK_DABI_OP_CALL,
    DAK_DABI_OP_JUMP,
    DAK_DABI_OP_JUMP_IF_FALSE,
    DAK_DABI_OP_RETURN
} DakDabiProgramOpcode;

typedef struct {
    DakDabiProgramOpcode opcode;
    uint32_t call_id;
    uint64_t dst;
    uint64_t auxiliary_dst;
    uint64_t lhs;
    uint64_t rhs;
    uint64_t target;
    int64_t immediate;
    const uint8_t *bytes;
    uint64_t byte_length;
} DakDabiInstruction;

typedef struct {
    const DakDabiInstruction *instructions;
    uint64_t instruction_count;
    uint64_t slot_count;
    uint64_t step_limit;
} DakDabiProgram;

typedef struct {
    uint64_t instruction_index;
    DakDabiStatus status;
    char message[160];
} DakDabiProgramError;

DakDabiStatus dak_dabi_lower_ir(
    const ReaperIrModule *module,
    DakDabiInstruction *output,
    uint64_t output_capacity,
    uint64_t step_limit,
    DakDabiProgram *program_out,
    DakDabiProgramError *error
);

DakDabiStatus dak_dabi_program_verify(
    const DakDabiProgram *program, DakDabiProgramError *error
);

/*
 * Executes a verified DABI64 runtime-call program. Strings and collections
 * use the runtime-call table. Iteration is lowered to iterator.begin,
 * iterator.next and verified conditional/unconditional branches. All slots
 * are owned by one cleanup frame and are dropped on every exit path.
 */
DakDabiStatus dak_dabi_program_execute(
    DakDabiRuntime *runtime,
    const DakDabiProgram *program,
    DakDabiValue *result,
    DakDabiProgramError *error
);

const char *dak_dabi_program_opcode_name(DakDabiProgramOpcode opcode);

#ifdef __cplusplus
}
#endif

#endif
