#include "duckos/abi/dabi64.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <stdio.h>

int main(void) {
    assert(DUCK_DABI64_MAJOR == 1u);
    assert(DUCK_DABI64_MINOR == 0u);
    assert(DUCK_DABI64_MAGIC == UINT32_C(0x49424144));
    assert(DUCK_DABI64_NOTE_TYPE == UINT32_C(0x44414249));
    assert(DUCK_DABI64_ELF_OSABI == 0xD5u);
    assert(DUCK_DABI64_ARCH_X86_64 == 1u);

    assert(sizeof(DuckValue) == 16u);
    assert(offsetof(DuckValue, payload) == 0u);
    assert(offsetof(DuckValue, kind) == 8u);
    assert(offsetof(DuckValue, flags) == 12u);
    assert(DUCK_VALUE_I64 == 1u);

    assert(sizeof(DuckCallFrame) == 48u);
    assert(offsetof(DuckCallFrame, magic) == 0u);
    assert(offsetof(DuckCallFrame, abi_major) == 4u);
    assert(offsetof(DuckCallFrame, byte_size) == 8u);
    assert(offsetof(DuckCallFrame, argument_count) == 12u);
    assert(offsetof(DuckCallFrame, capture_count) == 16u);
    assert(offsetof(DuckCallFrame, flags) == 20u);
    assert(offsetof(DuckCallFrame, arguments) == 32u);
    assert(offsetof(DuckCallFrame, captures) == 40u);
    assert(sizeof(DuckCallResult) == 16u);
    assert(offsetof(DuckCallResult, value) == 0u);

    puts("Duck DABI64 v1 layout matches the Pytyliki codegen contract");
    return 0;
}
