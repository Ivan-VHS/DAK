#include "kremniy_x86_64.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const kremniy_x86_64_instruction program[] = {
        {KREMNIY_X86_64_MOV_REG_IMM64, 0u, 0u, INT64_C(0x1122334455667788)},
        {KREMNIY_X86_64_MOV_REG_REG, 8u, 9u, 0},
        {KREMNIY_X86_64_XOR_REG_REG, 7u, 7u, 0},
        {KREMNIY_X86_64_ADD_REG_REG, 0u, 3u, 0},
        {KREMNIY_X86_64_SUB_REG_IMM32, 0u, 0u, 1},
        {KREMNIY_X86_64_PUSH_REG, 12u, 0u, 0},
        {KREMNIY_X86_64_POP_REG, 12u, 0u, 0},
        {KREMNIY_X86_64_CALL_REG, 0u, 0u, 0},
        {KREMNIY_X86_64_SYSCALL, 0u, 0u, 0},
        {KREMNIY_X86_64_RET, 0u, 0u, 0}
    };
    const uint8_t expected[] = {
        0x48, 0xB8, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11,
        0x4D, 0x89, 0xC8,
        0x48, 0x31, 0xFF,
        0x48, 0x01, 0xD8,
        0x48, 0x81, 0xE8, 0x01, 0x00, 0x00, 0x00,
        0x41, 0x54, 0x41, 0x5C,
        0xFF, 0xD0,
        0x0F, 0x05, 0xC3
    };
    kremniy_x86_64_code code;
    kremniy_x86_64_instruction invalid;

    assert(kremniy_x86_64_encode(program,
        sizeof(program) / sizeof(program[0]), &code) == KREMNIY_X86_64_OK);
    assert(code.size == sizeof(expected));
    assert(memcmp(code.bytes, expected, sizeof(expected)) == 0);
    assert(strcmp(kremniy_x86_64_status_code(KREMNIY_X86_64_OK),
                  "KREMNIY-X86-64-0000") == 0);

    invalid = (kremniy_x86_64_instruction){
        KREMNIY_X86_64_MOV_REG_REG, 16u, 0u, 0
    };
    assert(kremniy_x86_64_encode(&invalid, 1u, &code) ==
           KREMNIY_X86_64_INVALID_REGISTER);

    invalid = (kremniy_x86_64_instruction){
        KREMNIY_X86_64_ADD_REG_IMM32, 0u, 0u, INT64_C(0x100000000)
    };
    assert(kremniy_x86_64_encode(&invalid, 1u, &code) ==
           KREMNIY_X86_64_IMMEDIATE_RANGE);

    invalid = (kremniy_x86_64_instruction){
        KREMNIY_X86_64_NOP, 1u, 0u, 0
    };
    assert(kremniy_x86_64_encode(&invalid, 1u, &code) ==
           KREMNIY_X86_64_INVALID_ARGUMENT);

    invalid = (kremniy_x86_64_instruction){
        KREMNIY_X86_64_ADD_REG_REG, 0u, 1u, 1
    };
    assert(kremniy_x86_64_encode(&invalid, 1u, &code) ==
           KREMNIY_X86_64_INVALID_ARGUMENT);

    invalid = (kremniy_x86_64_instruction){
        (kremniy_x86_64_opcode)255, 0u, 0u, 0
    };
    assert(kremniy_x86_64_encode(&invalid, 1u, &code) ==
           KREMNIY_X86_64_UNSUPPORTED_INSTRUCTION);

    puts("KREMNIY x86-64 encoder tests passed");
    return 0;
}
