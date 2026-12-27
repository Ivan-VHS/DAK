#include "vhs_ir_verify.h"

#include <stdio.h>
#include <string.h>

#define PL_VHS_IR_MAX_SOURCE_BYTES UINT64_C(16777216)
#define PL_VHS_IR_MAX_WALL_TIME_MS UINT64_C(60000)

static void diagnostic_set(pl_vhs_ir_diagnostic_v1 *diagnostic,
                           pl_vhs_ir_status status,
                           uint32_t item_index,
                           uint64_t source_offset,
                           const char *message) {
    if (diagnostic == NULL) return;
    memset(diagnostic, 0, sizeof(*diagnostic));
    diagnostic->struct_size = (uint32_t)sizeof(*diagnostic);
    diagnostic->abi_version = PL_VHS_IR_ABI_VERSION;
    diagnostic->status = (uint32_t)status;
    diagnostic->item_index = item_index;
    diagnostic->source_byte_offset = source_offset;
    if (message != NULL) {
        (void)snprintf(diagnostic->message, sizeof(diagnostic->message), "%s", message);
    }
}

static int bounded_text(const char *text, size_t capacity) {
    size_t length = 0u;
    if (text == NULL || capacity == 0u) return 0;
    while (length < capacity && text[length] != '\0') ++length;
    return length != 0u && length < capacity;
}

static int header_valid(uint32_t struct_size, uint32_t abi_version,
                        size_t expected_size) {
    return abi_version == PL_VHS_IR_ABI_VERSION &&
           struct_size >= (uint32_t)expected_size;
}

static int source_span_valid(uint64_t start, uint64_t end, uint64_t source_bytes) {
    return start <= end && end <= source_bytes;
}

static int ownership_valid(uint32_t ownership) {
    return ownership >= PL_VHS_IR_OWNERSHIP_BORROWED &&
           ownership <= PL_VHS_IR_OWNERSHIP_TARGET_DEFINED;
}

static int effect_set_valid(uint64_t effects, uint64_t declared_effects) {
    return (effects & ~PL_VHS_IR_KNOWN_EFFECTS) == 0u &&
           (effects & ~declared_effects) == 0u;
}

static int type_index(const pl_vhs_ir_module_v1 *module, uint32_t id) {
    uint32_t index;
    for (index = 0u; index < module->type_count; ++index) {
        if (module->types[index].id == id) return (int)index;
    }
    return -1;
}

static int value_index(const pl_vhs_ir_module_v1 *module, uint32_t id) {
    uint32_t index;
    for (index = 0u; index < module->value_count; ++index) {
        if (module->values[index].id == id) return (int)index;
    }
    return -1;
}

static int block_index(const pl_vhs_ir_module_v1 *module, uint32_t id) {
    uint32_t index;
    for (index = 0u; index < module->block_count; ++index) {
        if (module->blocks[index].id == id) return (int)index;
    }
    return -1;
}


static pl_vhs_ir_status fail(pl_vhs_ir_diagnostic_v1 *diagnostic,
                             pl_vhs_ir_status status,
                             uint32_t item_index,
                             uint64_t source_offset,
                             const char *message) {
    diagnostic_set(diagnostic, status, item_index, source_offset, message);
    return status;
}

static pl_vhs_ir_status validate_module_header(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    if (module == NULL) {
        return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, 0u, 0u,
                    "VHS-IR module pointer is null");
    }
    if (!header_valid(module->struct_size, module->abi_version, sizeof(*module))) {
        return fail(diagnostic, PL_VHS_IR_UNSUPPORTED_ABI, 0u, 0u,
                    "VHS-IR module ABI version or structure size is unsupported");
    }
    if (!bounded_text(module->module_id, 256u) ||
        !bounded_text(module->source_id, 512u) ||
        !bounded_text(module->target_architecture, PL_VHS_IR_NAME_CAP) ||
        !bounded_text(module->target_abi, PL_VHS_IR_NAME_CAP) ||
        !bounded_text(module->calling_convention, PL_VHS_IR_NAME_CAP)) {
        return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, 0u, 0u,
                    "VHS-IR module, source and target identities must be non-empty and bounded");
    }
    if (module->source_bytes == 0u ||
        module->source_bytes > PL_VHS_IR_MAX_SOURCE_BYTES) {
        return fail(diagnostic, PL_VHS_IR_LIMIT_EXCEEDED, 0u, 0u,
                    "VHS-IR source byte length is outside the v1 limit");
    }
    if (module->types == NULL || module->values == NULL ||
        module->blocks == NULL || module->instructions == NULL ||
        module->type_count == 0u || module->value_count == 0u ||
        module->block_count == 0u || module->instruction_count == 0u) {
        return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, 0u, 0u,
                    "VHS-IR typed tables and control-flow graph must be present");
    }
    if (module->type_count > PL_VHS_IR_MAX_TYPES ||
        module->value_count > PL_VHS_IR_MAX_VALUES ||
        module->block_count > PL_VHS_IR_MAX_BLOCKS ||
        module->instruction_count > PL_VHS_IR_MAX_INSTRUCTIONS) {
        return fail(diagnostic, PL_VHS_IR_LIMIT_EXCEEDED, 0u, 0u,
                    "VHS-IR table exceeds its bounded v1 capacity");
    }
    if ((module->declared_effects & ~PL_VHS_IR_KNOWN_EFFECTS) != 0u) {
        return fail(diagnostic, PL_VHS_IR_INVALID_EFFECT, 0u, 0u,
                    "VHS-IR module declares an unknown effect bit");
    }
    return PL_VHS_IR_OK;
}

static pl_vhs_ir_status validate_types(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    uint32_t index;
    for (index = 0u; index < module->type_count; ++index) {
        const pl_vhs_ir_type_v1 *type = &module->types[index];
        uint32_t previous;
        if (!header_valid(type->struct_size, type->abi_version, sizeof(*type))) {
            return fail(diagnostic, PL_VHS_IR_UNSUPPORTED_ABI, index, 0u,
                        "VHS-IR type ABI version or structure size is unsupported");
        }
        if (type->id == PL_VHS_IR_ID_INVALID || type->flags != 0u) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, index, 0u,
                        "VHS-IR type identity or flags are invalid");
        }
        switch (type->kind) {
            case PL_VHS_IR_TYPE_UNIT:
            case PL_VHS_IR_TYPE_TEXT:
            case PL_VHS_IR_TYPE_OPAQUE_FOREIGN:
                if (type->bit_width != 0u) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index, 0u,
                                "non-scalar VHS-IR type cannot declare an integer width");
                }
                break;
            case PL_VHS_IR_TYPE_I64:
                if (type->bit_width != 64u) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index, 0u,
                                "signed integer type must have exactly 64 bits");
                }
                break;
            case PL_VHS_IR_TYPE_BOOL:
                if (type->bit_width != 1u) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index, 0u,
                                "boolean type must have exactly one bit");
                }
                break;
            default:
                return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index, 0u,
                            "VHS-IR type kind is unknown");
        }
        for (previous = 0u; previous < index; ++previous) {
            if (module->types[previous].id == type->id) {
                return fail(diagnostic, PL_VHS_IR_DUPLICATE_ID, index, 0u,
                            "VHS-IR type identity is duplicated");
            }
        }
    }
    return PL_VHS_IR_OK;
}

static pl_vhs_ir_status validate_blocks(
    const pl_vhs_ir_module_v1 *module,
    uint8_t instruction_used[PL_VHS_IR_MAX_INSTRUCTIONS],
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    uint32_t index;
    uint32_t total_instructions = 0u;
    for (index = 0u; index < module->block_count; ++index) {
        const pl_vhs_ir_block_v1 *block = &module->blocks[index];
        uint32_t previous;
        uint32_t offset;
        if (!header_valid(block->struct_size, block->abi_version, sizeof(*block)) ||
            !header_valid(block->terminator.struct_size,
                          block->terminator.abi_version,
                          sizeof(block->terminator))) {
            return fail(diagnostic, PL_VHS_IR_UNSUPPORTED_ABI, index, 0u,
                        "VHS-IR block or terminator ABI is unsupported");
        }
        if (block->id == PL_VHS_IR_ID_INVALID ||
            block->instruction_count > module->instruction_count ||
            block->instruction_start > module->instruction_count ||
            block->instruction_count >
                module->instruction_count - block->instruction_start) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, index, 0u,
                        "VHS-IR block instruction range is invalid");
        }
        for (previous = 0u; previous < index; ++previous) {
            if (module->blocks[previous].id == block->id) {
                return fail(diagnostic, PL_VHS_IR_DUPLICATE_ID, index, 0u,
                            "VHS-IR block identity is duplicated");
            }
        }
        if (block->instruction_count > UINT32_MAX - total_instructions) {
            return fail(diagnostic, PL_VHS_IR_LIMIT_EXCEEDED, index, 0u,
                        "VHS-IR instruction count overflowed");
        }
        total_instructions += block->instruction_count;
        for (offset = 0u; offset < block->instruction_count; ++offset) {
            const uint32_t instruction_id = block->instruction_start + offset;
            if (instruction_used[instruction_id] != 0u) {
                return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, index, 0u,
                            "VHS-IR block instruction ranges overlap");
            }
            instruction_used[instruction_id] = 1u;
        }
    }
    if (total_instructions != module->instruction_count) {
        return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, 0u, 0u,
                    "VHS-IR block ranges do not cover every instruction");
    }
    if (module->value_count != module->instruction_count) {
        return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, 0u, 0u,
                    "v1 executable profile requires one SSA result value per instruction");
    }
    return PL_VHS_IR_OK;
}

static pl_vhs_ir_status validate_values(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    uint32_t index;
    for (index = 0u; index < module->value_count; ++index) {
        const pl_vhs_ir_value_v1 *value = &module->values[index];
        uint32_t previous;
        int owner_block;
        if (!header_valid(value->struct_size, value->abi_version, sizeof(*value))) {
            return fail(diagnostic, PL_VHS_IR_UNSUPPORTED_ABI, index, 0u,
                        "VHS-IR value ABI version or structure size is unsupported");
        }
        if (value->reserved != 0u) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, index, 0u,
                        "VHS-IR value reserved field must be zero");
        }
        if (value->id == PL_VHS_IR_ID_INVALID || !ownership_valid(value->ownership)) {
            return fail(diagnostic, PL_VHS_IR_INVALID_OWNERSHIP, index, 0u,
                        "VHS-IR value identity or ownership is invalid");
        }
        if (type_index(module, value->type_id) < 0) {
            return fail(diagnostic, PL_VHS_IR_UNKNOWN_TYPE, index, 0u,
                        "VHS-IR value refers to an unknown type identity");
        }
        owner_block = block_index(module, value->definition_block_id);
        if (owner_block < 0) {
            return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, index, 0u,
                        "VHS-IR value definition refers to an unknown block");
        }
        if (value->definition_index >=
            module->blocks[(uint32_t)owner_block].instruction_count) {
            return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, index, 0u,
                        "VHS-IR value definition index is outside its block");
        }
        for (previous = 0u; previous < index; ++previous) {
            if (module->values[previous].id == value->id) {
                return fail(diagnostic, PL_VHS_IR_DUPLICATE_ID, index, 0u,
                            "VHS-IR value identity is duplicated");
            }
            if (module->values[previous].definition_block_id ==
                    value->definition_block_id &&
                module->values[previous].definition_index == value->definition_index) {
                return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, index, 0u,
                            "two VHS-IR values claim the same definition position");
            }
        }
    }
    return PL_VHS_IR_OK;
}

static pl_vhs_ir_status validate_operand(
    const pl_vhs_ir_module_v1 *module,
    uint32_t value_id,
    uint32_t block_id,
    uint32_t instruction_index,
    uint32_t *out_type_kind,
    pl_vhs_ir_diagnostic_v1 *diagnostic,
    uint32_t item_index,
    uint64_t source_offset) {
    int index = value_index(module, value_id);
    const pl_vhs_ir_value_v1 *value;
    int type;
    if (index < 0) {
        return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, item_index,
                    source_offset, "VHS-IR operand refers to an unknown value");
    }
    value = &module->values[(uint32_t)index];
    if (value->definition_block_id != block_id ||
        value->definition_index >= instruction_index) {
        return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, item_index,
                    source_offset, "v1 profile requires same-block earlier SSA definitions");
    }
    type = type_index(module, value->type_id);
    if (type < 0) {
        return fail(diagnostic, PL_VHS_IR_UNKNOWN_TYPE, item_index,
                    source_offset, "VHS-IR operand type is not registered");
    }
    if (out_type_kind != NULL) *out_type_kind = module->types[(uint32_t)type].kind;
    return PL_VHS_IR_OK;
}

static pl_vhs_ir_status validate_instructions(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    uint32_t index;
    for (index = 0u; index < module->instruction_count; ++index) {
        const pl_vhs_ir_instruction_v1 *instruction = &module->instructions[index];
        uint32_t block_id = PL_VHS_IR_ID_INVALID;
        uint32_t block_position = 0u;
        uint32_t block_cursor;
        uint32_t operand_types[2] = {0u, 0u};
        uint32_t output_type;
        const pl_vhs_ir_value_v1 *output_value;
        int output_index;
        uint32_t previous;
        pl_vhs_ir_status status;

        if (!header_valid(instruction->struct_size, instruction->abi_version,
                          sizeof(*instruction))) {
            return fail(diagnostic, PL_VHS_IR_UNSUPPORTED_ABI, index, 0u,
                        "VHS-IR instruction ABI version or structure size is unsupported");
        }
        for (block_cursor = 0u; block_cursor < module->block_count; ++block_cursor) {
            const pl_vhs_ir_block_v1 *block = &module->blocks[block_cursor];
            if (index >= block->instruction_start &&
                index - block->instruction_start < block->instruction_count) {
                block_id = block->id;
                block_position = index - block->instruction_start;
                break;
            }
        }
        if (block_id == PL_VHS_IR_ID_INVALID) {
            return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, index, 0u,
                        "VHS-IR instruction is not owned by a basic block");
        }
        if (!source_span_valid(instruction->source_start_byte,
                               instruction->source_end_byte,
                               module->source_bytes)) {
            return fail(diagnostic, PL_VHS_IR_INVALID_SOURCE_SPAN, index,
                        instruction->source_start_byte,
                        "VHS-IR instruction source span exceeds source bytes");
        }
        if (!effect_set_valid(instruction->effects, module->declared_effects)) {
            return fail(diagnostic, PL_VHS_IR_INVALID_EFFECT, index,
                        instruction->source_start_byte,
                        "VHS-IR instruction declares an unknown or undeclared effect");
        }
        if (instruction->id == PL_VHS_IR_ID_INVALID ||
            instruction->operand_count > 2u) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, index,
                        instruction->source_start_byte,
                        "VHS-IR instruction identity or operand count is invalid");
        }
        for (previous = 0u; previous < index; ++previous) {
            if (module->instructions[previous].id == instruction->id) {
                return fail(diagnostic, PL_VHS_IR_DUPLICATE_ID, index,
                            instruction->source_start_byte,
                            "VHS-IR instruction identity is duplicated");
            }
        }
        output_index = value_index(module, instruction->result_value_id);
        if (output_index < 0) {
            return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, index,
                        instruction->source_start_byte,
                        "VHS-IR instruction result value is not declared");
        }
        output_value = &module->values[(uint32_t)output_index];
        if (output_value->definition_block_id != block_id ||
            output_value->definition_index != block_position) {
            return fail(diagnostic, PL_VHS_IR_INVALID_DEFINITION, index,
                        instruction->source_start_byte,
                        "VHS-IR result definition does not match its instruction position");
        }
        output_type = module->types[(uint32_t)type_index(module, output_value->type_id)].kind;

        for (previous = 0u; previous < instruction->operand_count; ++previous) {
            status = validate_operand(module, instruction->operand_value_ids[previous],
                block_id, block_position, &operand_types[previous],
                diagnostic, index, instruction->source_start_byte);
            if (status != PL_VHS_IR_OK) return status;
        }
        if (instruction->operand_count == 0u &&
            (instruction->operand_value_ids[0] != PL_VHS_IR_ID_INVALID ||
             instruction->operand_value_ids[1] != PL_VHS_IR_ID_INVALID)) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, index,
                        instruction->source_start_byte,
                        "unused VHS-IR operand slots must use the invalid ID sentinel");
        }
        if (instruction->operand_count == 1u &&
            instruction->operand_value_ids[1] != PL_VHS_IR_ID_INVALID) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, index,
                        instruction->source_start_byte,
                        "unused VHS-IR operand slot must use the invalid ID sentinel");
        }
        switch (instruction->opcode) {
            case PL_VHS_IR_OP_CONST_I64:
                if (instruction->operand_count != 0u ||
                    output_type != PL_VHS_IR_TYPE_I64 ||
                    instruction->effects != 0u || instruction->bool_immediate != 0u) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index,
                                instruction->source_start_byte,
                                "const.i64 requires an i64 result, no operands and no effects");
                }
                break;
            case PL_VHS_IR_OP_CONST_BOOL:
                if (instruction->operand_count != 0u ||
                    output_type != PL_VHS_IR_TYPE_BOOL ||
                    instruction->bool_immediate > 1u ||
                    instruction->i64_immediate != 0 ||
                    instruction->effects != 0u) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index,
                                instruction->source_start_byte,
                                "const.bool requires a boolean result and a 0/1 immediate");
                }
                break;
            case PL_VHS_IR_OP_CONST_TEXT:
                if (instruction->operand_count != 0u ||
                    output_type != PL_VHS_IR_TYPE_TEXT ||
                    instruction->source_start_byte == instruction->source_end_byte ||
                    instruction->bool_immediate != 0u ||
                    instruction->i64_immediate != 0 ||
                    instruction->effects != 0u) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index,
                                instruction->source_start_byte,
                                "const.text requires a non-empty source-backed text span");
                }
                break;
            case PL_VHS_IR_OP_COPY:
                if (instruction->operand_count != 1u ||
                    operand_types[0] != output_type ||
                    instruction->effects != 0u ||
                    instruction->bool_immediate != 0u ||
                    instruction->i64_immediate != 0 ||
                    output_value->ownership !=
                        module->values[(uint32_t)value_index(module,
                            instruction->operand_value_ids[0])].ownership) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index,
                                instruction->source_start_byte,
                                "copy must preserve type and ownership without effects");
                }
                break;
            case PL_VHS_IR_OP_ADD_I64_CHECKED:
            case PL_VHS_IR_OP_SUB_I64_CHECKED:
            case PL_VHS_IR_OP_MUL_I64_CHECKED:
            case PL_VHS_IR_OP_DIV_I64_CHECKED:
                if (instruction->operand_count != 2u ||
                    output_type != PL_VHS_IR_TYPE_I64 ||
                    operand_types[0] != PL_VHS_IR_TYPE_I64 ||
                    operand_types[1] != PL_VHS_IR_TYPE_I64 ||
                    instruction->effects != PL_VHS_IR_EFFECT_PANIC ||
                    instruction->bool_immediate != 0u) {
                    return fail(diagnostic, PL_VHS_IR_TYPE_MISMATCH, index,
                                instruction->source_start_byte,
                                "checked i64 arithmetic requires two i64 operands, i64 result and panic effect");
                }
                break;
            case PL_VHS_IR_OP_EMIT:
                if (instruction->operand_count != 1u ||
                    output_type != PL_VHS_IR_TYPE_UNIT ||
                    instruction->effects != PL_VHS_IR_EFFECT_IO ||
                    instruction->bool_immediate != 0u ||
                    instruction->i64_immediate != 0) {
                    return fail(diagnostic, PL_VHS_IR_INVALID_EFFECT, index,
                                instruction->source_start_byte,
                                "emit requires one operand, unit result and io effect");
                }
                break;
            default:
                return fail(diagnostic, PL_VHS_IR_INVALID_OPCODE, index,
                            instruction->source_start_byte,
                            "VHS-IR opcode is outside the verified v1 subset");
        }
    }
    return PL_VHS_IR_OK;
}

static pl_vhs_ir_status validate_terminators(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    uint32_t block_cursor;
    for (block_cursor = 0u; block_cursor < module->block_count; ++block_cursor) {
        const pl_vhs_ir_block_v1 *block = &module->blocks[block_cursor];
        const pl_vhs_ir_terminator_v1 *term = &block->terminator;
        uint32_t operand_type = 0u;
        pl_vhs_ir_status status;
        if (term->kind < PL_VHS_IR_TERM_JUMP ||
            term->kind > PL_VHS_IR_TERM_UNREACHABLE ||
            term->operand_count > 1u || term->successor_count > 2u) {
            return fail(diagnostic, PL_VHS_IR_INVALID_CONTROL_FLOW, block_cursor,
                        term->source_start_byte,
                        "VHS-IR terminator kind or operand/successor count is invalid");
        }
        if (!source_span_valid(term->source_start_byte, term->source_end_byte,
                               module->source_bytes)) {
            return fail(diagnostic, PL_VHS_IR_INVALID_SOURCE_SPAN, block_cursor,
                        term->source_start_byte,
                        "VHS-IR terminator source span exceeds source bytes");
        }
        if (!effect_set_valid(term->effects, module->declared_effects)) {
            return fail(diagnostic, PL_VHS_IR_INVALID_EFFECT, block_cursor,
                        term->source_start_byte,
                        "VHS-IR terminator declares an unknown or undeclared effect");
        }
        if (term->successor_count == 0u &&
            (term->successor_block_ids[0] != PL_VHS_IR_ID_INVALID ||
             term->successor_block_ids[1] != PL_VHS_IR_ID_INVALID)) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, block_cursor,
                        term->source_start_byte,
                        "unused successor slots must use the invalid ID sentinel");
        }
        if (term->successor_count == 1u &&
            term->successor_block_ids[1] != PL_VHS_IR_ID_INVALID) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, block_cursor,
                        term->source_start_byte,
                        "unused successor slot must use the invalid ID sentinel");
        }
        if (term->operand_count == 0u &&
            term->operand_value_ids[0] != PL_VHS_IR_ID_INVALID) {
            return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, block_cursor,
                        term->source_start_byte,
                        "unused terminator operand slot must use the invalid ID sentinel");
        }
        if (term->operand_count == 1u) {
            if (term->successor_count < 2u &&
                term->successor_block_ids[1] != PL_VHS_IR_ID_INVALID) {
                return fail(diagnostic, PL_VHS_IR_INVALID_ARGUMENT, block_cursor,
                            term->source_start_byte,
                            "unused successor slot must use the invalid ID sentinel");
            }
            status = validate_operand(module, term->operand_value_ids[0],
                block->id, block->instruction_count, &operand_type,
                diagnostic, block_cursor, term->source_start_byte);
            if (status != PL_VHS_IR_OK) return status;
        }
        switch (term->kind) {
            case PL_VHS_IR_TERM_JUMP:
                if (term->operand_count != 0u || term->successor_count != 1u ||
                    term->effects != 0u) goto invalid_term;
                break;
            case PL_VHS_IR_TERM_BRANCH:
                if (term->operand_count != 1u || term->successor_count != 2u ||
                    operand_type != PL_VHS_IR_TYPE_BOOL || term->effects != 0u)
                    goto invalid_term;
                break;
            case PL_VHS_IR_TERM_RETURN:
                if (term->successor_count != 0u) goto invalid_term;
                break;
            case PL_VHS_IR_TERM_THROW:
                if (term->operand_count != 1u || term->successor_count != 0u ||
                    (term->effects & PL_VHS_IR_EFFECT_PANIC) == 0u)
                    goto invalid_term;
                break;
            case PL_VHS_IR_TERM_UNREACHABLE:
                if (term->operand_count != 0u || term->successor_count != 0u ||
                    term->effects != 0u) goto invalid_term;
                break;
            default:
                goto invalid_term;
        }
        continue;
invalid_term:
        return fail(diagnostic, PL_VHS_IR_INVALID_CONTROL_FLOW, block_cursor,
                    term->source_start_byte,
                    "VHS-IR terminator violates its control-flow contract");
    }
    return PL_VHS_IR_OK;
}

static pl_vhs_ir_status validate_cfg(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    uint8_t visited[PL_VHS_IR_MAX_BLOCKS] = {0u};
    uint32_t queue[PL_VHS_IR_MAX_BLOCKS];
    uint32_t queue_start = 0u, queue_end = 0u;
    int entry = block_index(module, module->entry_block_id);
    uint32_t block_cursor;
    if (entry < 0) {
        return fail(diagnostic, PL_VHS_IR_INVALID_CONTROL_FLOW, 0u, 0u,
                    "VHS-IR entry block does not exist");
    }
    for (block_cursor = 0u; block_cursor < module->block_count; ++block_cursor) {
        const pl_vhs_ir_terminator_v1 *term = &module->blocks[block_cursor].terminator;
        uint32_t edge;
        for (edge = 0u; edge < term->successor_count; ++edge) {
            int target = block_index(module, term->successor_block_ids[edge]);
            if (target < 0) {
                return fail(diagnostic, PL_VHS_IR_INVALID_CONTROL_FLOW,
                            block_cursor, term->source_start_byte,
                            "VHS-IR edge points to an unknown block");
            }
            if ((uint32_t)target <= block_cursor) {
                return fail(diagnostic, PL_VHS_IR_INVALID_CONTROL_FLOW,
                            block_cursor, term->source_start_byte,
                            "v1 profile requires forward-only acyclic basic-block order");
            }
        }
    }
    queue[queue_end++] = (uint32_t)entry;
    visited[(uint32_t)entry] = 1u;
    while (queue_start < queue_end) {
        const uint32_t current = queue[queue_start++];
        const pl_vhs_ir_terminator_v1 *term =
            &module->blocks[current].terminator;
        uint32_t edge;
        for (edge = 0u; edge < term->successor_count; ++edge) {
            int target = block_index(module, term->successor_block_ids[edge]);
            if (target >= 0 && visited[(uint32_t)target] == 0u) {
                if (queue_end >= PL_VHS_IR_MAX_BLOCKS) {
                    return fail(diagnostic, PL_VHS_IR_LIMIT_EXCEEDED,
                                current, term->source_start_byte,
                                "VHS-IR CFG traversal exceeded its bounded queue");
                }
                visited[(uint32_t)target] = 1u;
                queue[queue_end++] = (uint32_t)target;
            }
        }
    }
    for (block_cursor = 0u; block_cursor < module->block_count; ++block_cursor) {
        if (visited[block_cursor] == 0u) {
            return fail(diagnostic, PL_VHS_IR_UNREACHABLE_BLOCK, block_cursor, 0u,
                        "VHS-IR module contains an unreachable block");
        }
    }
    return PL_VHS_IR_OK;
}

pl_vhs_ir_status pl_vhs_ir_verify_v1(
    const pl_vhs_ir_module_v1 *module,
    pl_vhs_ir_diagnostic_v1 *diagnostic) {
    uint8_t instruction_used[PL_VHS_IR_MAX_INSTRUCTIONS] = {0u};
    uint64_t estimated_memory;
    uint64_t minimum_steps;
    pl_vhs_ir_status status;
    if (diagnostic != NULL) {
        memset(diagnostic, 0, sizeof(*diagnostic));
        diagnostic->struct_size = (uint32_t)sizeof(*diagnostic);
        diagnostic->abi_version = PL_VHS_IR_ABI_VERSION;
    }
    status = validate_module_header(module, diagnostic);
    if (status != PL_VHS_IR_OK) return status;

    if (module->recursion_budget != 0u ||
        module->memory_budget_bytes == 0u ||
        module->step_budget == 0u ||
        module->wall_time_budget_ms == 0u ||
        module->wall_time_budget_ms > PL_VHS_IR_MAX_WALL_TIME_MS) {
        return fail(diagnostic, PL_VHS_IR_BUDGET_EXCEEDED, 0u, 0u,
                    "v1 requires bounded memory, steps, zero recursion and wall time <= 60 seconds");
    }

    status = validate_types(module, diagnostic);
    if (status != PL_VHS_IR_OK) return status;
    status = validate_blocks(module, instruction_used, diagnostic);
    if (status != PL_VHS_IR_OK) return status;
    status = validate_values(module, diagnostic);
    if (status != PL_VHS_IR_OK) return status;
    status = validate_instructions(module, diagnostic);
    if (status != PL_VHS_IR_OK) return status;
    status = validate_terminators(module, diagnostic);
    if (status != PL_VHS_IR_OK) return status;
    status = validate_cfg(module, diagnostic);
    if (status != PL_VHS_IR_OK) return status;

    minimum_steps = (uint64_t)module->instruction_count + module->block_count;
    if (module->step_budget < minimum_steps) {
        return fail(diagnostic, PL_VHS_IR_BUDGET_EXCEEDED, 0u, 0u,
                    "static instruction and terminator count exceeds the step budget");
    }
    estimated_memory = (uint64_t)module->type_count * sizeof(pl_vhs_ir_type_v1) +
        (uint64_t)module->value_count * sizeof(pl_vhs_ir_value_v1) +
        (uint64_t)module->block_count * sizeof(pl_vhs_ir_block_v1) +
        (uint64_t)module->instruction_count * sizeof(pl_vhs_ir_instruction_v1);
    if (estimated_memory > module->memory_budget_bytes) {
        return fail(diagnostic, PL_VHS_IR_BUDGET_EXCEEDED, 0u, 0u,
                    "caller-owned VHS-IR tables exceed the declared memory budget");
    }
    return PL_VHS_IR_OK;
}

const char *pl_vhs_ir_status_name(pl_vhs_ir_status status) {
    switch (status) {
        case PL_VHS_IR_OK: return "ok";
        case PL_VHS_IR_INVALID_ARGUMENT: return "invalid_argument";
        case PL_VHS_IR_UNSUPPORTED_ABI: return "unsupported_abi";
        case PL_VHS_IR_LIMIT_EXCEEDED: return "limit_exceeded";
        case PL_VHS_IR_DUPLICATE_ID: return "duplicate_id";
        case PL_VHS_IR_UNKNOWN_TYPE: return "unknown_type";
        case PL_VHS_IR_TYPE_MISMATCH: return "type_mismatch";
        case PL_VHS_IR_INVALID_OWNERSHIP: return "invalid_ownership";
        case PL_VHS_IR_INVALID_DEFINITION: return "invalid_definition";
        case PL_VHS_IR_INVALID_OPCODE: return "invalid_opcode";
        case PL_VHS_IR_INVALID_EFFECT: return "invalid_effect";
        case PL_VHS_IR_INVALID_SOURCE_SPAN: return "invalid_source_span";
        case PL_VHS_IR_INVALID_CONTROL_FLOW: return "invalid_control_flow";
        case PL_VHS_IR_UNREACHABLE_BLOCK: return "unreachable_block";
        case PL_VHS_IR_BUDGET_EXCEEDED: return "budget_exceeded";
        case PL_VHS_IR_INVALID_TARGET: return "invalid_target";
        default: return "unknown_status";
    }
}
