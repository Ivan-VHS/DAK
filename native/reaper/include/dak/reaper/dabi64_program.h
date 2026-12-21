#ifndef DAK_DABI64_PROGRAM_H
#define DAK_DABI64_PROGRAM_H

#include "dak/reaper/dabi64.h"
#include "reaper/ir.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DABI_PROGRAM_NO_SLOT UINT64_MAX
#define DAK_DABI_PROGRAM_MAX_SLOTS 65536u

/*
 * DAK's verified integer IR execution slice.
 *
 * This is deliberately not a second DABI64 module ABI. Host resources and
 * cross-module calls use DakDabi64HostV1 / DakDabi64ModuleV1 from dabi64.h.
 * The program slice below lowers the currently supported pure i64 Reaper IR.
 */
typedef enum {
    DAK_DABI_OP_INVALID = 0,
    DAK_DABI_OP_CONST_I64,
    DAK_DABI_OP_ADD_I64,
    DAK_DABI_OP_SUB_I64,
    DAK_DABI_OP_MUL_I64,
    DAK_DABI_OP_DIV_I64,
    DAK_DABI_OP_RETURN
} DakDabiProgramOpcode;

typedef struct {
    DakDabiProgramOpcode opcode;
    uint64_t dst;
    uint64_t lhs;
    uint64_t rhs;
    int64_t immediate;
} DakDabiInstruction;

typedef struct {
    const DakDabiInstruction *instructions;
    uint64_t instruction_count;
    uint64_t slot_count;
    uint64_t step_limit;
} DakDabiProgram;

typedef struct {
    uint64_t instruction_index;
    DakDabi64Status status;
    char message[160];
} DakDabiProgramError;

DakDabi64Status dak_dabi_lower_ir(
    const ReaperIrModule *module,
    DakDabiInstruction *output,
    uint64_t output_capacity,
    uint64_t step_limit,
    DakDabiProgram *program_out,
    DakDabiProgramError *error
);

DakDabi64Status dak_dabi_program_verify(
    const DakDabiProgram *program, DakDabiProgramError *error
);

/*
 * Execute the verified, pure i64 slice with caller-supplied DABI64 host
 * allocation. The result is a DakDabi64Value of kind I64. All scratch
 * storage is released through the same versioned host on every exit path.
 */
DakDabi64Status dak_dabi_program_execute(
    const DakDabi64HostV1 *host,
    const DakDabiProgram *program,
    DakDabi64Value *result,
    DakDabiProgramError *error
);

const char *dak_dabi_program_opcode_name(DakDabiProgramOpcode opcode);

#ifdef __cplusplus
}
#endif

#endif
