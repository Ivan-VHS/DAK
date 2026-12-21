#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/reaper/dabi64_program.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t output[256];
    uint64_t output_length;
    int fail_writes;
} ProgramHost;

static int32_t program_write(void *context, int64_t fd, const uint8_t *bytes,
                             uint64_t length, uint64_t *written) {
    ProgramHost *host = (ProgramHost *)context;
    if (host->fail_writes || fd != 1) return -1;
    uint64_t count = length > 5u ? 5u : length;
    if (count > sizeof host->output - host->output_length) return -1;
    memcpy(host->output + (size_t)host->output_length, bytes, (size_t)count);
    host->output_length += count;
    *written = count;
    return 0;
}

static void test_runtime_program_each(void) {
    static const uint8_t red[] = "red";
    static const uint8_t blue[] = "blue";
    ProgramHost state = {0};
    DakDabiHostV1 host = {
        DAK_DABI64_VERSION, (uint32_t)sizeof(DakDabiHostV1),
        &state, program_write, NULL, NULL, NULL
    };
    DakDabiRuntime runtime;
    assert(dak_dabi_runtime_init(&runtime, &host, NULL) == DAK_DABI_OK);

    const DakDabiInstruction code[] = {
        {DAK_DABI_OP_CONST_STRING, 0u, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, DAK_DABI_PROGRAM_NO_SLOT, 0u, 0, red, 3u},
        {DAK_DABI_OP_CONST_STRING, 0u, 1u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, DAK_DABI_PROGRAM_NO_SLOT, 0u, 0, blue, 4u},
        {DAK_DABI_OP_CALL, DAK_DABI_CALL_ARRAY_NEW, 2u,
         DAK_DABI_PROGRAM_NO_SLOT, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {DAK_DABI_OP_CALL, DAK_DABI_CALL_ARRAY_PUSH, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 2u, 0u, 0u, 0, NULL, 0u},
        {DAK_DABI_OP_CALL, DAK_DABI_CALL_ARRAY_PUSH, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 2u, 1u, 0u, 0, NULL, 0u},
        {DAK_DABI_OP_CALL, DAK_DABI_CALL_ITER_BEGIN, 3u,
         DAK_DABI_PROGRAM_NO_SLOT, 2u, DAK_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {DAK_DABI_OP_CALL, DAK_DABI_CALL_ITER_NEXT, 4u, 5u, 3u,
         DAK_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {DAK_DABI_OP_JUMP_IF_FALSE, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 4u, DAK_DABI_PROGRAM_NO_SLOT, 10u, 0, NULL, 0u},
        {DAK_DABI_OP_CALL, DAK_DABI_CALL_EMIT, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 5u, DAK_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u},
        {DAK_DABI_OP_JUMP, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 6u, 0, NULL, 0u},
        {DAK_DABI_OP_RETURN, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 1u, DAK_DABI_PROGRAM_NO_SLOT, 0u, 0, NULL, 0u}
    };
    DakDabiProgram program = {code, 11u, 6u, 100u};
    DakDabiProgramError error;
    DakDabiValue result;
    assert(dak_dabi_program_verify(&program, &error) == DAK_DABI_OK);
    assert(dak_dabi_program_execute(&runtime, &program, &result, &error) == DAK_DABI_OK);
    assert(result.tag == DAK_DABI_TAG_STRING);
    assert(state.output_length == 9u);
    assert(memcmp(state.output, "red\nblue\n", 9u) == 0);
    dak_dabi_value_drop(&runtime, &result);
    assert(runtime.live_objects == 0u);

    state.fail_writes = 1;
    assert(dak_dabi_program_execute(&runtime, &program, &result, &error) == DAK_DABI_IO_ERROR);
    assert(runtime.live_objects == 0u);
    assert(dak_dabi_runtime_destroy(&runtime) == DAK_DABI_OK);
}

static void test_canonical_ir_lowering(void) {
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
    DakDabiValue result;
    ProgramHost host_state = {0};
    DakDabiHostV1 host = {
        DAK_DABI64_VERSION, (uint32_t)sizeof(DakDabiHostV1),
        &host_state, program_write, NULL, NULL, NULL
    };
    DakDabiRuntime runtime;

    assert(dak_dabi_runtime_init(&runtime, &host, NULL) == DAK_DABI_OK);
    assert(dak_dabi_lower_ir(&module, instructions, 4u, 40u,
                                &program, &error) == DAK_DABI_OK);
    assert(dak_dabi_program_execute(&runtime, &program, &result, &error) ==
           DAK_DABI_OK);
    assert(result.tag == DAK_DABI_TAG_I64 && result.payload.i64 == 42);
    dak_dabi_value_drop(&runtime, &result);
    assert(runtime.live_objects == 0u);
    assert(dak_dabi_runtime_destroy(&runtime) == DAK_DABI_OK);
}

static void test_verifier_rejects_bad_control_flow(void) {
    const DakDabiInstruction code[] = {
        {DAK_DABI_OP_JUMP, 0u, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, DAK_DABI_PROGRAM_NO_SLOT,
         DAK_DABI_PROGRAM_NO_SLOT, 99u, 0, NULL, 0u}
    };
    DakDabiProgram program = {code, 1u, 1u, 20u};
    assert(dak_dabi_program_verify(&program, NULL) == DAK_DABI_RANGE_ERROR);
}

int main(void) {
    test_runtime_program_each();
    test_verifier_rejects_bad_control_flow();
    test_canonical_ir_lowering();
    puts("DABI64 runtime-call program tests passed");
    return 0;
}
