#include "kremniy_elf64.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    uint8_t first[KREMNIY_ELF64_PROBE_SIZE];
    uint8_t second[KREMNIY_ELF64_PROBE_SIZE];
    size_t first_size = 0u;
    size_t second_size = 0u;

    assert(kremniy_emit_probe_elf64(first, sizeof(first), &first_size) ==
           KREMNIY_ELF64_OK);
    assert(kremniy_emit_probe_elf64(second, sizeof(second), &second_size) ==
           KREMNIY_ELF64_OK);
    assert(first_size == KREMNIY_ELF64_PROBE_SIZE);
    assert(second_size == first_size);
    assert(memcmp(first, second, first_size) == 0);
    assert(first[0] == 0x7fu && first[1] == (uint8_t)'E' &&
           first[2] == (uint8_t)'L' && first[3] == (uint8_t)'F');
    assert(first[4] == 2u && first[5] == 1u);
    assert(first[18] == 62u && first[19] == 0u);
    assert(kremniy_emit_probe_elf64(first, 16u, &first_size) ==
           KREMNIY_ELF64_BUFFER_TOO_SMALL);
    assert(kremniy_emit_probe_elf64(NULL, sizeof(first), &first_size) ==
           KREMNIY_ELF64_INVALID_ARGUMENT);
    assert(strcmp(kremniy_elf64_status_code(KREMNIY_ELF64_OK),
                  "KREMNIY-ELF64-0000") == 0);

    {
        const uint8_t text[] = {0x48u, 0x31u, 0xC0u, 0xC3u};
        uint8_t object[KREMNIY_ELF64_MAX_OBJECT_SIZE];
        size_t object_size = 0u;
        size_t section_table;
        size_t text_offset;
        size_t text_size;
        assert(kremniy_emit_x86_64_elf64_object(
            object, sizeof(object), text, sizeof(text), "entry_point", 11u,
            &object_size) == KREMNIY_ELF64_OK);
        assert(object_size > KREMNIY_ELF64_PROBE_SIZE - 64u);
        assert(object[0] == 0x7fu && object[1] == (uint8_t)'E' &&
               object[2] == (uint8_t)'L' && object[3] == (uint8_t)'F');
        assert(object[18] == 62u && object[19] == 0u);
        section_table = (size_t)object[40] |
                        ((size_t)object[41] << 8u) |
                        ((size_t)object[42] << 16u) |
                        ((size_t)object[43] << 24u);
        text_offset = (size_t)object[section_table + 64u + 24u] |
                      ((size_t)object[section_table + 64u + 25u] << 8u) |
                      ((size_t)object[section_table + 64u + 26u] << 16u) |
                      ((size_t)object[section_table + 64u + 27u] << 24u);
        text_size = (size_t)object[section_table + 64u + 32u] |
                    ((size_t)object[section_table + 64u + 33u] << 8u) |
                    ((size_t)object[section_table + 64u + 34u] << 16u) |
                    ((size_t)object[section_table + 64u + 35u] << 24u);
        assert(text_size == sizeof(text));
        assert(memcmp(object + text_offset, text, sizeof(text)) == 0);
        assert(kremniy_emit_x86_64_elf64_object(
            object, object_size - 1u, text, sizeof(text), "entry_point", 11u,
            &object_size) == KREMNIY_ELF64_BUFFER_TOO_SMALL);
        assert(object_size == 0u);
        assert(kremniy_emit_x86_64_elf64_object(
            object, sizeof(object), text, sizeof(text), "../bad", 6u,
            &object_size) == KREMNIY_ELF64_INVALID_ELF_INPUT);
    }
    puts("Pytyliki KREMNIY ELF64 writer tests passed");
    return 0;
}
