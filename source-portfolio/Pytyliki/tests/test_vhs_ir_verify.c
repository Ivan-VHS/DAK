#include "vhs_ir_verify.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void set_type(pl_vhs_ir_type_v1 *type, uint32_t id, uint32_t kind, uint32_t width) {
    memset(type, 0, sizeof(*type));
    type->struct_size = (uint32_t)sizeof(*type);
    type->abi_version = PL_VHS_IR_ABI_VERSION;
    type->id = id;
    type->kind = kind;
    type->bit_width = width;
}

static void set_value(pl_vhs_ir_value_v1 *value, uint32_t id, uint32_t type_id,
                      uint32_t block_id, uint32_t instruction_index) {
    memset(value, 0, sizeof(*value));
    value->struct_size = (uint32_t)sizeof(*value);
    value->abi_version = PL_VHS_IR_ABI_VERSION;
    value->id = id;
    value->type_id = type_id;
    value->ownership = PL_VHS_IR_OWNERSHIP_OWNED;
    value->definition_block_id = block_id;
    value->definition_index = instruction_index;
}

static void set_instruction(pl_vhs_ir_instruction_v1 *instruction, uint32_t id,
                            uint32_t opcode, uint32_t result_value,
                            uint32_t operand_count, uint32_t operand0,
                            uint32_t operand1, uint64_t effects,
                            uint64_t span_start, uint64_t span_end) {
    memset(instruction, 0, sizeof(*instruction));
    instruction->struct_size = (uint32_t)sizeof(*instruction);
    instruction->abi_version = PL_VHS_IR_ABI_VERSION;
    instruction->id = id;
    instruction->opcode = opcode;
    instruction->result_value_id = result_value;
    instruction->operand_count = operand_count;
    instruction->operand_value_ids[0] = operand0;
    instruction->operand_value_ids[1] = operand1;
    instruction->effects = effects;
    instruction->source_start_byte = span_start;
    instruction->source_end_byte = span_end;
}

static void set_terminator(pl_vhs_ir_terminator_v1 *term, uint32_t kind,
                           uint32_t operand_count, uint32_t operand0,
                           uint32_t successor_count, uint32_t successor0,
                           uint32_t successor1, uint64_t effects,
                           uint64_t span_start, uint64_t span_end) {
    memset(term, 0, sizeof(*term));
    term->struct_size = (uint32_t)sizeof(*term);
    term->abi_version = PL_VHS_IR_ABI_VERSION;
    term->kind = kind;
    term->operand_count = operand_count;
    term->operand_value_ids[0] = operand0;
    term->successor_count = successor_count;
    term->successor_block_ids[0] = successor0;
    term->successor_block_ids[1] = successor1;
    term->effects = effects;
    term->source_start_byte = span_start;
    term->source_end_byte = span_end;
}

static void set_block(pl_vhs_ir_block_v1 *block, uint32_t id,
                      uint32_t start, uint32_t count,
                      const pl_vhs_ir_terminator_v1 *term) {
    memset(block, 0, sizeof(*block));
    block->struct_size = (uint32_t)sizeof(*block);
    block->abi_version = PL_VHS_IR_ABI_VERSION;
    block->id = id;
    block->instruction_start = start;
    block->instruction_count = count;
    block->terminator = *term;
}

static void set_module(pl_vhs_ir_module_v1 *module,
                       const pl_vhs_ir_type_v1 *types, uint32_t type_count,
                       const pl_vhs_ir_value_v1 *values, uint32_t value_count,
                       const pl_vhs_ir_block_v1 *blocks, uint32_t block_count,
                       const pl_vhs_ir_instruction_v1 *instructions, uint32_t instruction_count,
                       uint64_t source_bytes, uint32_t entry_id) {
    memset(module, 0, sizeof(*module));
    module->struct_size = (uint32_t)sizeof(*module);
    module->abi_version = PL_VHS_IR_ABI_VERSION;
    module->module_id = "test.vhs-ir";
    module->source_id = "test.rpr";
    module->source_bytes = source_bytes;
    module->types = types;
    module->type_count = type_count;
    module->values = values;
    module->value_count = value_count;
    module->blocks = blocks;
    module->block_count = block_count;
    module->instructions = instructions;
    module->instruction_count = instruction_count;
    module->declared_effects = PL_VHS_IR_EFFECT_PANIC | PL_VHS_IR_EFFECT_IO;
    module->target_architecture = "x86_64";
    module->target_abi = "DABI64";
    module->calling_convention = "sysv64";
    module->entry_block_id = entry_id;
    module->memory_budget_bytes = UINT64_C(1048576);
    module->step_budget = 10000u;
    module->recursion_budget = 0u;
    module->wall_time_budget_ms = 1000u;
}

static void test_valid_checked_arithmetic(void) {
    pl_vhs_ir_type_v1 types[2];
    pl_vhs_ir_value_v1 values[3];
    pl_vhs_ir_instruction_v1 instructions[3];
    pl_vhs_ir_terminator_v1 term;
    pl_vhs_ir_block_v1 blocks[1];
    pl_vhs_ir_module_v1 module;
    pl_vhs_ir_diagnostic_v1 diagnostic;

    set_type(&types[0], 1u, PL_VHS_IR_TYPE_I64, 64u);
    set_type(&types[1], 2u, PL_VHS_IR_TYPE_UNIT, 0u);
    set_value(&values[0], 10u, 1u, 0u, 0u);
    set_value(&values[1], 11u, 1u, 0u, 1u);
    set_value(&values[2], 12u, 1u, 0u, 2u);
    set_instruction(&instructions[0], 20u, PL_VHS_IR_OP_CONST_I64, 10u,
                    0u, PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 2u);
    instructions[0].i64_immediate = 40;
    set_instruction(&instructions[1], 21u, PL_VHS_IR_OP_CONST_I64, 11u,
                    0u, PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 3u, 5u);
    instructions[1].i64_immediate = 2;
    set_instruction(&instructions[2], 22u, PL_VHS_IR_OP_ADD_I64_CHECKED, 12u,
                    2u, 10u, 11u, PL_VHS_IR_EFFECT_PANIC, 0u, 5u);
    set_terminator(&term, PL_VHS_IR_TERM_RETURN, 1u, 12u, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 5u);
    set_block(&blocks[0], 0u, 0u, 3u, &term);
    set_module(&module, types, 2u, values, 3u, blocks, 1u,
               instructions, 3u, 5u, 0u);

    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_OK);
    assert(diagnostic.status == PL_VHS_IR_OK);
}

static void test_valid_branching_cfg(void) {
    pl_vhs_ir_type_v1 types[1];
    pl_vhs_ir_value_v1 values[1];
    pl_vhs_ir_instruction_v1 instructions[1];
    pl_vhs_ir_terminator_v1 terms[3];
    pl_vhs_ir_block_v1 blocks[3];
    pl_vhs_ir_module_v1 module;
    pl_vhs_ir_diagnostic_v1 diagnostic;

    set_type(&types[0], 1u, PL_VHS_IR_TYPE_BOOL, 1u);
    set_value(&values[0], 100u, 1u, 0u, 0u);
    set_instruction(&instructions[0], 200u, PL_VHS_IR_OP_CONST_BOOL, 100u,
                    0u, PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    instructions[0].bool_immediate = 1u;
    set_terminator(&terms[0], PL_VHS_IR_TERM_BRANCH, 1u, 100u, 2u,
                   1u, 2u, 0u, 0u, 1u);
    set_terminator(&terms[1], PL_VHS_IR_TERM_RETURN, 0u, PL_VHS_IR_ID_INVALID, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 1u, 1u);
    set_terminator(&terms[2], PL_VHS_IR_TERM_RETURN, 0u, PL_VHS_IR_ID_INVALID, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 1u, 1u);
    set_block(&blocks[0], 0u, 0u, 1u, &terms[0]);
    set_block(&blocks[1], 1u, 1u, 0u, &terms[1]);
    set_block(&blocks[2], 2u, 1u, 0u, &terms[2]);
    set_module(&module, types, 1u, values, 1u, blocks, 3u,
               instructions, 1u, 1u, 0u);

    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_OK);
}

static void test_out_of_range_source_span_is_rejected(void) {
    pl_vhs_ir_type_v1 type;
    pl_vhs_ir_value_v1 value;
    pl_vhs_ir_instruction_v1 instruction;
    pl_vhs_ir_terminator_v1 term;
    pl_vhs_ir_block_v1 block;
    pl_vhs_ir_module_v1 module;
    pl_vhs_ir_diagnostic_v1 diagnostic;
    set_type(&type, 1u, PL_VHS_IR_TYPE_I64, 64u);
    set_value(&value, 1u, 1u, 0u, 0u);
    set_instruction(&instruction, 1u, PL_VHS_IR_OP_CONST_I64, 1u, 0u,
                    PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 6u);
    set_terminator(&term, PL_VHS_IR_TERM_RETURN, 1u, 1u, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 2u);
    set_block(&block, 0u, 0u, 1u, &term);
    set_module(&module, &type, 1u, &value, 1u, &block, 1u,
               &instruction, 1u, 5u, 0u);
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) ==
           PL_VHS_IR_INVALID_SOURCE_SPAN);
}

static void test_missing_panic_effect_and_type_mismatch_are_rejected(void) {
    pl_vhs_ir_type_v1 types[2];
    pl_vhs_ir_value_v1 values[3];
    pl_vhs_ir_instruction_v1 instructions[3];
    pl_vhs_ir_terminator_v1 term;
    pl_vhs_ir_block_v1 block;
    pl_vhs_ir_module_v1 module;
    pl_vhs_ir_diagnostic_v1 diagnostic;

    set_type(&types[0], 1u, PL_VHS_IR_TYPE_I64, 64u);
    set_type(&types[1], 2u, PL_VHS_IR_TYPE_BOOL, 1u);
    set_value(&values[0], 10u, 1u, 0u, 0u);
    set_value(&values[1], 11u, 1u, 0u, 1u);
    set_value(&values[2], 12u, 1u, 0u, 2u);
    set_instruction(&instructions[0], 20u, PL_VHS_IR_OP_CONST_I64, 10u,
                    0u, PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_instruction(&instructions[1], 21u, PL_VHS_IR_OP_CONST_I64, 11u,
                    0u, PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 1u, 2u);
    set_instruction(&instructions[2], 22u, PL_VHS_IR_OP_ADD_I64_CHECKED, 12u,
                    2u, 10u, 11u, 0u, 0u, 2u);
    set_terminator(&term, PL_VHS_IR_TERM_RETURN, 1u, 12u, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 2u);
    set_block(&block, 0u, 0u, 3u, &term);
    set_module(&module, types, 2u, values, 3u, &block, 1u,
               instructions, 3u, 2u, 0u);
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_TYPE_MISMATCH);

    instructions[2].effects = PL_VHS_IR_EFFECT_PANIC;
    values[1].type_id = 2u;
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_TYPE_MISMATCH);
}

static void test_use_before_definition_and_bad_successor_are_rejected(void) {
    pl_vhs_ir_type_v1 type;
    pl_vhs_ir_value_v1 values[2];
    pl_vhs_ir_instruction_v1 instructions[2];
    pl_vhs_ir_terminator_v1 term;
    pl_vhs_ir_block_v1 block;
    pl_vhs_ir_module_v1 module;
    pl_vhs_ir_diagnostic_v1 diagnostic;

    set_type(&type, 1u, PL_VHS_IR_TYPE_I64, 64u);
    set_value(&values[0], 10u, 1u, 0u, 0u);
    set_value(&values[1], 11u, 1u, 0u, 1u);
    set_instruction(&instructions[0], 20u, PL_VHS_IR_OP_COPY, 10u, 1u,
                    11u, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_instruction(&instructions[1], 21u, PL_VHS_IR_OP_CONST_I64, 11u, 0u,
                    PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 1u, 2u);
    set_terminator(&term, PL_VHS_IR_TERM_RETURN, 1u, 10u, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 2u);
    set_block(&block, 0u, 0u, 2u, &term);
    set_module(&module, &type, 1u, values, 2u, &block, 1u,
               instructions, 2u, 2u, 0u);
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_INVALID_DEFINITION);

    set_instruction(&instructions[0], 20u, PL_VHS_IR_OP_CONST_I64, 10u, 0u,
                    PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_instruction(&instructions[1], 21u, PL_VHS_IR_OP_COPY, 11u, 1u,
                    10u, PL_VHS_IR_ID_INVALID, 0u, 1u, 2u);
    set_terminator(&term, PL_VHS_IR_TERM_JUMP, 0u, PL_VHS_IR_ID_INVALID, 1u,
                   7u, PL_VHS_IR_ID_INVALID, 0u, 0u, 2u);
    set_block(&block, 0u, 0u, 2u, &term);
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_INVALID_CONTROL_FLOW);
}

static void test_duplicate_and_unreachable_blocks_are_rejected(void) {
    pl_vhs_ir_type_v1 type;
    pl_vhs_ir_value_v1 value;
    pl_vhs_ir_instruction_v1 instruction;
    pl_vhs_ir_terminator_v1 terms[2];
    pl_vhs_ir_block_v1 blocks[2];
    pl_vhs_ir_module_v1 module;
    pl_vhs_ir_diagnostic_v1 diagnostic;

    set_type(&type, 1u, PL_VHS_IR_TYPE_I64, 64u);
    set_value(&value, 1u, 1u, 0u, 0u);
    set_instruction(&instruction, 1u, PL_VHS_IR_OP_CONST_I64, 1u, 0u,
                    PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_terminator(&terms[0], PL_VHS_IR_TERM_RETURN, 1u, 1u, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_terminator(&terms[1], PL_VHS_IR_TERM_RETURN, 0u, PL_VHS_IR_ID_INVALID, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_block(&blocks[0], 0u, 0u, 1u, &terms[0]);
    set_block(&blocks[1], 0u, 1u, 0u, &terms[1]);
    set_module(&module, &type, 1u, &value, 1u, blocks, 2u,
               &instruction, 1u, 1u, 0u);
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_DUPLICATE_ID);

    set_block(&blocks[1], 1u, 1u, 0u, &terms[1]);
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_UNREACHABLE_BLOCK);
}

static void test_backward_edges_and_budgets_are_rejected(void) {
    pl_vhs_ir_type_v1 type;
    pl_vhs_ir_value_v1 value;
    pl_vhs_ir_instruction_v1 instruction;
    pl_vhs_ir_terminator_v1 terms[2];
    pl_vhs_ir_block_v1 blocks[2];
    pl_vhs_ir_module_v1 module;
    pl_vhs_ir_diagnostic_v1 diagnostic;

    set_type(&type, 1u, PL_VHS_IR_TYPE_I64, 64u);
    set_value(&value, 1u, 1u, 0u, 0u);
    set_instruction(&instruction, 1u, PL_VHS_IR_OP_CONST_I64, 1u, 0u,
                    PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_terminator(&terms[0], PL_VHS_IR_TERM_JUMP, 0u, PL_VHS_IR_ID_INVALID, 1u,
                   1u, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_terminator(&terms[1], PL_VHS_IR_TERM_JUMP, 0u, PL_VHS_IR_ID_INVALID, 1u,
                   0u, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_block(&blocks[0], 0u, 0u, 1u, &terms[0]);
    set_block(&blocks[1], 1u, 1u, 0u, &terms[1]);
    set_module(&module, &type, 1u, &value, 1u, blocks, 2u,
               &instruction, 1u, 1u, 0u);
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_INVALID_CONTROL_FLOW);

    set_terminator(&terms[0], PL_VHS_IR_TERM_RETURN, 1u, 1u, 0u,
                   PL_VHS_IR_ID_INVALID, PL_VHS_IR_ID_INVALID, 0u, 0u, 1u);
    set_block(&blocks[0], 0u, 0u, 1u, &terms[0]);
    set_module(&module, &type, 1u, &value, 1u, blocks, 1u,
               &instruction, 1u, 1u, 0u);
    module.block_count = 1u;
    module.step_budget = 1u;
    assert(pl_vhs_ir_verify_v1(&module, &diagnostic) == PL_VHS_IR_BUDGET_EXCEEDED);
}

int main(void) {
    test_valid_checked_arithmetic();
    test_valid_branching_cfg();
    test_out_of_range_source_span_is_rejected();
    test_missing_panic_effect_and_type_mismatch_are_rejected();
    test_use_before_definition_and_bad_successor_are_rejected();
    test_duplicate_and_unreachable_blocks_are_rejected();
    test_backward_edges_and_budgets_are_rejected();
    puts("VHS-IR verifier tests: 7 groups passed");
    return 0;
}
