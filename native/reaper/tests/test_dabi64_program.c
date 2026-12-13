#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/reaper/dabi64_program.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t allocations;
    size_t releases;
} ProgramHost;

static void *program_allocate(void *context, uint64_t size, uint64_t alignment) {
    ProgramHost *state = (ProgramHost *)context;
    (void)alignment;
    if (size == 0u || size > SIZE_MAX) return NULL;
    void *memory = malloc((size_t)size);
    if (memory != NULL) ++state->allocations;
    return memory;
}

static void program_release(void *context, void *allocation) {
    ProgramHost *state = (ProgramHost *)context;
    if (allocation != NULL) {
        ++state->releases;
        free(allocation);
    }
}

static void program_log(void *context, uint32_t level,
                        const char *message, uint64_t length) {
    (void)context;
    (void)level;
    (void)message;
    (void)length;
}

static DakDabi64HostV1 make_host(ProgramHost *state) {
    DakDabi64HostV1 host = {
        DAK_DABI64_ABI_VERSION,
        (uint32_t)sizeof(DakDabi64HostV1),
        state,
        program_allocate,
        program_release,
        program_log
    };
    return host;
}

static int64_t result_i64(const DakDabi64Value *value) {
    int64_t result = 0;
    assert(value != NULL);
    assert(value->kind == DAK_DABI64_VALUE_I64);
    assert(value->flags == 0u && value->length == 0u);
    memcpy(&result, &value->payload, sizeof(result));
    return result;
}

static void test_canonical_ir_lowering_and_execution(void) {
    const ReaperIrNode nodes[] = {
        {REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64,
         REAPER_IR_NO_VALUE, REAPER_IR_NO_VALUE, 19, 1u, 1u},
        {REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64,
         REAPER_IR_NO_VALUE, REAPER_IR_NO_VALUE, 23, 1u, 5u},
        {REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0u, 1u, 0, 1u, 3u},
        {REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2u,
         REAPER_IR_NO_VALUE, 0, 1u, 1u}
    };
    const ReaperIrModule module = {nodes, 4u};
    DakDabiInstruction instructions[4];
    DakDabiProgram program;
    DakDabiProgramError error;
    DakDabi64Value result = {0};
    ProgramHost state = {0};
    const DakDabi64HostV1 host = make_host(&state);

    assert(dak_dabi_lower_ir(&module, instructions, 4u, 40u,
                             &program, &error) == DAK_DABI64_OK);
    assert(dak_dabi_program_verify(&program, &error) == DAK_DABI64_OK);
    assert(dak_dabi_program_execute(&host, &program, &result, &error) ==
           DAK_DABI64_OK);
    assert(result_i64(&result) == 42);
    assert(state.allocations == 1u && state.releases == 1u);
}

static void test_overflow_and_division_are_checked(void) {
    const DakDabiInstruction overflow_code[] = {
        {DAK_DABI_OP_CONST_I64, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, INT64_MAX},
        {DAK_DABI_OP_CONST_I64, 1u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 1},
        {DAK_DABI_OP_ADD_I64, 2u, 0u, 1u, 0},
        {DAK_DABI_OP_RETURN, DAK_DABI_PROGRAM_NO_SLOT, 2u,
         DAK_DABI_PROGRAM_NO_SLOT, 0}
    };
    const DakDabiInstruction divide_code[] = {
        {DAK_DABI_OP_CONST_I64, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 10},
        {DAK_DABI_OP_CONST_I64, 1u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 0},
        {DAK_DABI_OP_DIV_I64, 2u, 0u, 1u, 0},
        {DAK_DABI_OP_RETURN, DAK_DABI_PROGRAM_NO_SLOT, 2u,
         DAK_DABI_PROGRAM_NO_SLOT, 0}
    };
    const DakDabiProgram overflow = {overflow_code, 4u, 3u, 10u};
    const DakDabiProgram divide = {divide_code, 4u, 3u, 10u};
    ProgramHost state = {0};
    const DakDabi64HostV1 host = make_host(&state);
    DakDabiProgramError error;
    DakDabi64Value result = {0};

    assert(dak_dabi_program_execute(&host, &overflow, &result, &error) ==
           DAK_DABI64_EXECUTION_ERROR);
    assert(result.kind == DAK_DABI64_VALUE_UNIT);
    assert(dak_dabi_program_execute(&host, &divide, &result, &error) ==
           DAK_DABI64_EXECUTION_ERROR);
    assert(result.kind == DAK_DABI64_VALUE_UNIT);
    assert(state.allocations == state.releases);
}

static void test_verifier_rejects_invalid_programs(void) {
    const DakDabiInstruction no_return_code[] = {
        {DAK_DABI_OP_CONST_I64, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 7}
    };
    const DakDabiInstruction invalid_slot_code[] = {
        {DAK_DABI_OP_ADD_I64, 2u, 0u, 1u, 0},
        {DAK_DABI_OP_RETURN, DAK_DABI_PROGRAM_NO_SLOT, 2u,
         DAK_DABI_PROGRAM_NO_SLOT, 0}
    };
    const DakDabiProgram no_return = {no_return_code, 1u, 1u, 10u};
    const DakDabiProgram invalid_slot = {invalid_slot_code, 2u, 2u, 10u};
    DakDabiProgramError error;

    assert(dak_dabi_program_verify(&no_return, &error) ==
           DAK_DABI64_INVALID_VALUE);
    assert(dak_dabi_program_verify(&invalid_slot, &error) ==
           DAK_DABI64_INVALID_VALUE);
}

static void test_step_limit(void) {
    const DakDabiInstruction code[] = {
        {DAK_DABI_OP_CONST_I64, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 42},
        {DAK_DABI_OP_RETURN, DAK_DABI_PROGRAM_NO_SLOT, 0u,
         DAK_DABI_PROGRAM_NO_SLOT, 0}
    };
    const DakDabiProgram program = {code, 2u, 1u, 1u};
    ProgramHost state = {0};
    const DakDabi64HostV1 host = make_host(&state);
    DakDabiProgramError error;
    DakDabi64Value result = {0};

    assert(dak_dabi_program_execute(&host, &program, &result, &error) ==
           DAK_DABI64_EXECUTION_ERROR);
    assert(state.allocations == state.releases);
}

int main(void) {
    test_canonical_ir_lowering_and_execution();
    test_overflow_and_division_are_checked();
    test_verifier_rejects_invalid_programs();
    test_step_limit();
    puts("DABI64 integer IR program tests passed");
    return 0;
}
