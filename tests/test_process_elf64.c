#ifdef NDEBUG
#undef NDEBUG
#endif

#include "elf64.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_ELF_FILE_SIZE 4097u
#define TEST_ELF_HEADER_OFFSET 0u
#define TEST_ELF_PROGRAM_OFFSET 64u
#define TEST_ELF_DATA_OFFSET 4096u
#define TEST_ELF_BASE UINT64_C(0x0000400000000000)

typedef struct TestElf64Header {
    uint8_t ident[16];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint64_t entry;
    uint64_t program_offset;
    uint64_t section_offset;
    uint32_t flags;
    uint16_t header_size;
    uint16_t program_entry_size;
    uint16_t program_count;
    uint16_t section_entry_size;
    uint16_t section_count;
    uint16_t section_names_index;
} TestElf64Header;

typedef struct TestElf64Program {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint64_t alignment;
} TestElf64Program;

_Static_assert(sizeof(TestElf64Header) == 64u, "test ELF header layout mismatch");
_Static_assert(sizeof(TestElf64Program) == 56u, "test program header layout mismatch");

static void write_valid_elf(
    uint8_t file[TEST_ELF_FILE_SIZE],
    TestElf64Header *header_out,
    TestElf64Program *program_out
) {
    TestElf64Header header = {0};
    TestElf64Program program = {0};

    memset(file, 0, TEST_ELF_FILE_SIZE);
    header.ident[0] = 0x7fu;
    header.ident[1] = (uint8_t)'E';
    header.ident[2] = (uint8_t)'L';
    header.ident[3] = (uint8_t)'F';
    header.ident[4] = 2u;
    header.ident[5] = 1u;
    header.ident[6] = 1u;
    header.type = 2u;
    header.machine = 62u;
    header.version = 1u;
    header.entry = TEST_ELF_BASE;
    header.program_offset = TEST_ELF_PROGRAM_OFFSET;
    header.header_size = (uint16_t)sizeof(header);
    header.program_entry_size = (uint16_t)sizeof(program);
    header.program_count = 1u;

    program.type = 1u;
    program.flags = DAKBOOT_ELF64_PF_R | DAKBOOT_ELF64_PF_X;
    program.offset = TEST_ELF_DATA_OFFSET;
    program.virtual_address = TEST_ELF_BASE;
    program.file_size = 1u;
    program.memory_size = 4096u;
    program.alignment = 4096u;

    memcpy(file + TEST_ELF_HEADER_OFFSET, &header, sizeof(header));
    memcpy(file + TEST_ELF_PROGRAM_OFFSET, &program, sizeof(program));
    file[TEST_ELF_DATA_OFFSET] = 0xc3u;

    if (header_out != NULL) *header_out = header;
    if (program_out != NULL) *program_out = program;
}

static void test_valid_image(void) {
    uint8_t file[TEST_ELF_FILE_SIZE];
    dakboot_elf_image image = {0};

    write_valid_elf(file, NULL, NULL);
    assert(dakboot_elf64_inspect(file, sizeof(file), &image) == DAKBOOT_ELF_OK);
    assert(image.entry == TEST_ELF_BASE);
    assert(image.segment_count == 1u);
    assert(image.segments[0].file_offset == TEST_ELF_DATA_OFFSET);
    assert(image.segments[0].virtual_address == TEST_ELF_BASE);
    assert(image.segments[0].file_size == 1u);
    assert(image.segments[0].memory_size == 4096u);
    assert(image.segments[0].flags ==
           (DAKBOOT_ELF64_PF_R | DAKBOOT_ELF64_PF_X));
}

static void test_rejects_bad_identity_and_machine(void) {
    uint8_t file[TEST_ELF_FILE_SIZE];
    dakboot_elf_image image = {0};
    TestElf64Header header;

    write_valid_elf(file, &header, NULL);
    header.ident[0] = 0u;
    memcpy(file, &header, sizeof(header));
    assert(dakboot_elf64_inspect(file, sizeof(file), &image) ==
           DAKBOOT_ELF_BAD_MAGIC);

    write_valid_elf(file, &header, NULL);
    header.machine = 3u;
    memcpy(file, &header, sizeof(header));
    assert(dakboot_elf64_inspect(file, sizeof(file), &image) ==
           DAKBOOT_ELF_UNSUPPORTED_IMAGE);
}

static void test_rejects_writable_executable_segment(void) {
    uint8_t file[TEST_ELF_FILE_SIZE];
    dakboot_elf_image image = {0};
    TestElf64Program program;

    write_valid_elf(file, NULL, &program);
    program.flags |= DAKBOOT_ELF64_PF_W;
    memcpy(file + TEST_ELF_PROGRAM_OFFSET, &program, sizeof(program));
    assert(dakboot_elf64_inspect(file, sizeof(file), &image) ==
           DAKBOOT_ELF_MALFORMED);
}

static void test_rejects_entry_outside_executable_segment(void) {
    uint8_t file[TEST_ELF_FILE_SIZE];
    dakboot_elf_image image = {0};
    TestElf64Header header;

    write_valid_elf(file, &header, NULL);
    header.entry += UINT64_C(0x2000);
    memcpy(file, &header, sizeof(header));
    assert(dakboot_elf64_inspect(file, sizeof(file), &image) ==
           DAKBOOT_ELF_NO_EXECUTABLE_ENTRY);
}

static void test_rejects_program_table_outside_file(void) {
    uint8_t file[TEST_ELF_FILE_SIZE];
    dakboot_elf_image image = {0};
    TestElf64Header header;

    write_valid_elf(file, &header, NULL);
    header.program_offset = UINT64_MAX - 8u;
    memcpy(file, &header, sizeof(header));
    assert(dakboot_elf64_inspect(file, sizeof(file), &image) ==
           DAKBOOT_ELF_MALFORMED);
}

static void test_rejects_too_many_load_segments(void) {
    uint8_t file[TEST_ELF_FILE_SIZE];
    dakboot_elf_image image = {0};
    TestElf64Header header;
    TestElf64Program program = {0};

    memset(file, 0, sizeof(file));
    header = (TestElf64Header){0};
    header.ident[0] = 0x7fu;
    header.ident[1] = (uint8_t)'E';
    header.ident[2] = (uint8_t)'L';
    header.ident[3] = (uint8_t)'F';
    header.ident[4] = 2u;
    header.ident[5] = 1u;
    header.ident[6] = 1u;
    header.type = 2u;
    header.machine = 62u;
    header.version = 1u;
    header.entry = TEST_ELF_BASE;
    header.program_offset = TEST_ELF_PROGRAM_OFFSET;
    header.header_size = (uint16_t)sizeof(header);
    header.program_entry_size = (uint16_t)sizeof(program);
    header.program_count = DAKBOOT_ELF64_MAX_LOAD_SEGMENTS + 1u;
    memcpy(file, &header, sizeof(header));

    program.type = 1u;
    program.flags = DAKBOOT_ELF64_PF_R | DAKBOOT_ELF64_PF_X;
    program.offset = TEST_ELF_DATA_OFFSET;
    program.virtual_address = TEST_ELF_BASE;
    program.file_size = 0u;
    program.memory_size = 4096u;
    program.alignment = 4096u;

    for (uint32_t index = 0u; index < header.program_count; ++index) {
        program.virtual_address = TEST_ELF_BASE + (uint64_t)index * 4096u;
        memcpy(file + TEST_ELF_PROGRAM_OFFSET +
                   (size_t)index * sizeof(program),
               &program, sizeof(program));
    }

    assert(dakboot_elf64_inspect(file, sizeof(file), &image) ==
           DAKBOOT_ELF_TOO_MANY_SEGMENTS);
}

int main(void) {
    test_valid_image();
    test_rejects_bad_identity_and_machine();
    test_rejects_writable_executable_segment();
    test_rejects_entry_outside_executable_segment();
    test_rejects_program_table_outside_file();
    test_rejects_too_many_load_segments();
    puts("DAK ELF64 process loader tests passed");
    return 0;
}
