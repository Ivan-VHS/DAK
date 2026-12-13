#include "dak/reaper/dabi64_program.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static DakDabi64Status program_fail(
    DakDabiProgramError *error, uint64_t index,
    DakDabi64Status status, const char *message
) {
    if (error != NULL) {
        error->instruction_index = index;
        error->status = status;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static int add_i64_checked(int64_t left, int64_t right, int64_t *out) {
    if ((right > 0 && left > INT64_MAX - right) ||
        (right < 0 && left < INT64_MIN - right)) return 0;
    *out = left + right;
    return 1;
}

static int sub_i64_checked(int64_t left, int64_t right, int64_t *out) {
    if ((right < 0 && left > INT64_MAX + right) ||
        (right > 0 && left < INT64_MIN + right)) return 0;
    *out = left - right;
    return 1;
}

static int mul_i64_checked(int64_t left, int64_t right, int64_t *out) {
    if (left == 0 || right == 0) {
        *out = 0;
        return 1;
    }
    if ((left == -1 && right == INT64_MIN) ||
        (right == -1 && left == INT64_MIN)) return 0;
    if (left > 0) {
        if ((right > 0 && left > INT64_MAX / right) ||
            (right < 0 && right < INT64_MIN / left)) return 0;
    } else {
        if ((right > 0 && left < INT64_MIN / right) ||
            (right < 0 && left < INT64_MAX / right)) return 0;
    }
    *out = left * right;
    return 1;
}

static int value_to_i64(const DakDabi64Value *value, int64_t *out) {
    if (value == NULL || out == NULL ||
        value->kind != DAK_DABI64_VALUE_I64 || value->flags != 0u ||
        value->length != 0u) return 0;
    memcpy(out, &value->payload, sizeof(*out));
    return 1;
}

static DakDabi64Value value_from_i64(int64_t value) {
    DakDabi64Value result = {0};
    result.kind = DAK_DABI64_VALUE_I64;
    memcpy(&result.payload, &value, sizeof(value));
    return result;
}

DakDabi64Status dak_dabi_lower_ir(
    const ReaperIrModule *module,
    DakDabiInstruction *output,
    uint64_t output_capacity,
    uint64_t step_limit,
    DakDabiProgram *program_out,
    DakDabiProgramError *error
) {
    ReaperIrError ir_error;
    if (program_out != NULL) memset(program_out, 0, sizeof(*program_out));
    if (error != NULL) {
        error->instruction_index = 0u;
        error->status = DAK_DABI64_OK;
        error->message[0] = '\0';
    }
    if (module == NULL || module->nodes == NULL || output == NULL ||
        program_out == NULL || step_limit == 0u || module->length == 0u ||
        module->length > DAK_DABI_PROGRAM_MAX_SLOTS ||
        output_capacity < (uint64_t)module->length) {
        return program_fail(error, 0u, DAK_DABI64_INVALID_ARGUMENT,
                            "valid IR, output storage and positive step limit are required");
    }
    if (!reaper_ir_verify(module, &ir_error)) {
        return program_fail(error, (uint64_t)ir_error.node_index,
                            DAK_DABI64_INVALID_VALUE, ir_error.message);
    }

    for (size_t i = 0u; i < module->length; ++i) {
        const ReaperIrNode *node = &module->nodes[i];
        DakDabiInstruction instruction;
        memset(&instruction, 0, sizeof(instruction));
        instruction.dst = (uint64_t)i;
        instruction.lhs = DAK_DABI_PROGRAM_NO_SLOT;
        instruction.rhs = DAK_DABI_PROGRAM_NO_SLOT;
        instruction.opcode = DAK_DABI_OP_INVALID;

        switch (node->opcode) {
        case REAPER_IR_OP_CONST_I64:
            instruction.opcode = DAK_DABI_OP_CONST_I64;
            instruction.immediate = node->immediate;
            break;
        case REAPER_IR_OP_ADD_I64:
            instruction.opcode = DAK_DABI_OP_ADD_I64;
            instruction.lhs = node->lhs;
            instruction.rhs = node->rhs;
            break;
        case REAPER_IR_OP_SUB_I64:
            instruction.opcode = DAK_DABI_OP_SUB_I64;
            instruction.lhs = node->lhs;
            instruction.rhs = node->rhs;
            break;
        case REAPER_IR_OP_MUL_I64:
            instruction.opcode = DAK_DABI_OP_MUL_I64;
            instruction.lhs = node->lhs;
            instruction.rhs = node->rhs;
            break;
        case REAPER_IR_OP_DIV_I64:
            instruction.opcode = DAK_DABI_OP_DIV_I64;
            instruction.lhs = node->lhs;
            instruction.rhs = node->rhs;
            break;
        case REAPER_IR_OP_RETURN:
            instruction.opcode = DAK_DABI_OP_RETURN;
            instruction.dst = DAK_DABI_PROGRAM_NO_SLOT;
            instruction.lhs = node->lhs;
            break;
        default:
            return program_fail(error, (uint64_t)i, DAK_DABI64_INVALID_VALUE,
                                "IR opcode is outside the verified DABI64 i64 slice");
        }
        output[i] = instruction;
    }

    program_out->instructions = output;
    program_out->instruction_count = (uint64_t)module->length;
    program_out->slot_count = (uint64_t)module->length;
    program_out->step_limit = step_limit;
    return dak_dabi_program_verify(program_out, error);
}

DakDabi64Status dak_dabi_program_verify(
    const DakDabiProgram *program, DakDabiProgramError *error
) {
    if (error != NULL) {
        error->instruction_index = 0u;
        error->status = DAK_DABI64_OK;
        error->message[0] = '\0';
    }
    if (program == NULL || program->instructions == NULL ||
        program->instruction_count == 0u || program->step_limit == 0u) {
        return program_fail(error, 0u, DAK_DABI64_INVALID_ARGUMENT,
                            "program, instructions and positive step limit are required");
    }
    if (program->slot_count == 0u ||
        program->slot_count > DAK_DABI_PROGRAM_MAX_SLOTS ||
        program->instruction_count > program->slot_count) {
        return program_fail(error, 0u, DAK_DABI64_INVALID_VALUE,
                            "program slot or instruction count exceeds the supported range");
    }

    uint64_t returns = 0u;
    for (uint64_t i = 0u; i < program->instruction_count; ++i) {
        const DakDabiInstruction *instruction = &program->instructions[i];
        switch (instruction->opcode) {
        case DAK_DABI_OP_CONST_I64:
            if (instruction->dst >= program->slot_count ||
                instruction->lhs != DAK_DABI_PROGRAM_NO_SLOT ||
                instruction->rhs != DAK_DABI_PROGRAM_NO_SLOT) {
                return program_fail(error, i, DAK_DABI64_INVALID_VALUE,
                                    "CONST_I64 destination or unused slots are invalid");
            }
            break;
        case DAK_DABI_OP_ADD_I64:
        case DAK_DABI_OP_SUB_I64:
        case DAK_DABI_OP_MUL_I64:
        case DAK_DABI_OP_DIV_I64:
            if (instruction->dst >= program->slot_count ||
                instruction->lhs >= program->slot_count ||
                instruction->rhs >= program->slot_count) {
                return program_fail(error, i, DAK_DABI64_INVALID_VALUE,
                                    "integer operation references an invalid slot");
            }
            break;
        case DAK_DABI_OP_RETURN:
            if (i + 1u != program->instruction_count ||
                instruction->dst != DAK_DABI_PROGRAM_NO_SLOT ||
                instruction->lhs >= program->slot_count ||
                instruction->rhs != DAK_DABI_PROGRAM_NO_SLOT) {
                return program_fail(error, i, DAK_DABI64_INVALID_VALUE,
                                    "RETURN must be final and reference one valid result slot");
            }
            ++returns;
            break;
        default:
            return program_fail(error, i, DAK_DABI64_INVALID_VALUE,
                                "program opcode is outside the verified i64 subset");
        }
    }
    if (returns != 1u) {
        return program_fail(error, program->instruction_count,
                            DAK_DABI64_INVALID_VALUE,
                            "program must contain exactly one final RETURN");
    }
    return DAK_DABI64_OK;
}

DakDabi64Status dak_dabi_program_execute(
    const DakDabi64HostV1 *host,
    const DakDabiProgram *program,
    DakDabi64Value *result,
    DakDabiProgramError *error
) {
    DakDabi64Status status = dak_dabi64_validate_host(host);
    int64_t *slots = NULL;
    uint64_t slot_bytes = 0u;
    int returned = 0;

    if (result != NULL) memset(result, 0, sizeof(*result));
    if (status != DAK_DABI64_OK)
        return program_fail(error, 0u, status, "DABI64 host validation failed");
    if (result == NULL)
        return program_fail(error, 0u, DAK_DABI64_INVALID_ARGUMENT,
                            "result output is required");
    status = dak_dabi_program_verify(program, error);
    if (status != DAK_DABI64_OK) return status;
    if (program->slot_count > UINT64_MAX / (uint64_t)sizeof(*slots))
        return program_fail(error, 0u, DAK_DABI64_INVALID_VALUE,
                            "slot storage size overflows");

    slot_bytes = program->slot_count * (uint64_t)sizeof(*slots);
    slots = (int64_t *)host->allocate(host->context, slot_bytes, (uint64_t)_Alignof(int64_t));
    if (slots == NULL)
        return program_fail(error, 0u, DAK_DABI64_OUT_OF_MEMORY,
                            "DABI64 host could not allocate execution slots");
    memset(slots, 0, (size_t)slot_bytes);

    for (uint64_t pc = 0u; pc < program->instruction_count; ++pc) {
        const DakDabiInstruction *instruction = &program->instructions[pc];
        if (pc >= program->step_limit) {
            status = program_fail(error, pc, DAK_DABI64_EXECUTION_ERROR,
                                  "DABI64 program step limit exceeded");
            goto cleanup;
        }
        switch (instruction->opcode) {
        case DAK_DABI_OP_CONST_I64:
            slots[instruction->dst] = instruction->immediate;
            break;
        case DAK_DABI_OP_ADD_I64:
            if (!add_i64_checked(slots[instruction->lhs],
                                 slots[instruction->rhs],
                                 &slots[instruction->dst])) {
                status = program_fail(error, pc, DAK_DABI64_EXECUTION_ERROR,
                                      "i64 addition overflow");
                goto cleanup;
            }
            break;
        case DAK_DABI_OP_SUB_I64:
            if (!sub_i64_checked(slots[instruction->lhs],
                                 slots[instruction->rhs],
                                 &slots[instruction->dst])) {
                status = program_fail(error, pc, DAK_DABI64_EXECUTION_ERROR,
                                      "i64 subtraction overflow");
                goto cleanup;
            }
            break;
        case DAK_DABI_OP_MUL_I64:
            if (!mul_i64_checked(slots[instruction->lhs],
                                 slots[instruction->rhs],
                                 &slots[instruction->dst])) {
                status = program_fail(error, pc, DAK_DABI64_EXECUTION_ERROR,
                                      "i64 multiplication overflow");
                goto cleanup;
            }
            break;
        case DAK_DABI_OP_DIV_I64:
            if (slots[instruction->rhs] == 0 ||
                (slots[instruction->lhs] == INT64_MIN &&
                 slots[instruction->rhs] == -1)) {
                status = program_fail(error, pc, DAK_DABI64_EXECUTION_ERROR,
                                      "i64 division is undefined");
                goto cleanup;
            }
            slots[instruction->dst] =
                slots[instruction->lhs] / slots[instruction->rhs];
            break;
        case DAK_DABI_OP_RETURN:
            *result = value_from_i64(slots[instruction->lhs]);
            returned = 1;
            status = DAK_DABI64_OK;
            goto cleanup;
        default:
            status = program_fail(error, pc, DAK_DABI64_INVALID_VALUE,
                                  "unsupported instruction reached execution");
            goto cleanup;
        }
    }
    status = program_fail(error, program->instruction_count,
                          DAK_DABI64_EXECUTION_ERROR,
                          "program ended without RETURN");

cleanup:
    host->release(host->context, slots);
    if (!returned && result != NULL) memset(result, 0, sizeof(*result));
    return status;
}

const char *dak_dabi_program_opcode_name(DakDabiProgramOpcode opcode) {
    switch (opcode) {
    case DAK_DABI_OP_CONST_I64: return "const.i64";
    case DAK_DABI_OP_ADD_I64: return "add.i64";
    case DAK_DABI_OP_SUB_I64: return "sub.i64";
    case DAK_DABI_OP_MUL_I64: return "mul.i64";
    case DAK_DABI_OP_DIV_I64: return "div.i64";
    case DAK_DABI_OP_RETURN: return "return";
    default: return "invalid";
    }
}
