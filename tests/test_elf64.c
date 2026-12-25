#include "duckboot/elf64.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#pragma pack(push, 1)
typedef struct test_elf64_header {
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
} test_elf64_header;

typedef struct test_elf64_phdr {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint64_t alignment;
} test_elf64_phdr;
#pragma pack(pop)

static uint8_t image[8192];

static void build_image(uint32_t flags)
{
    test_elf64_header header = {0};
    test_elf64_phdr segment = {0};

    memset(image, 0, sizeof(image));
    header.ident[0] = 0x7fu;
    header.ident[1] = 'E';
    header.ident[2] = 'L';
    header.ident[3] = 'F';
    header.ident[4] = 2u;
    header.ident[5] = 1u;
    header.ident[6] = 1u;
    header.type = 2u;
    header.machine = 62u;
    header.version = 1u;
    header.entry = UINT64_C(0x0000400000000000);
    header.program_offset = sizeof(header);
    header.header_size = sizeof(header);
    header.program_entry_size = sizeof(segment);
    header.program_count = 1u;

    segment.type = 1u; /* PT_LOAD */
    segment.flags = flags;
    segment.offset = 0x1000u;
    segment.virtual_address = header.entry;
    segment.physical_address = header.entry;
    segment.file_size = 1u;
    segment.memory_size = 0x1000u;
    segment.alignment = 0x1000u;

    memcpy(image, &header, sizeof(header));
    memcpy(image + sizeof(header), &segment, sizeof(segment));
    image[0x1000u] = 0xc3u;
}

static void put_u32(uint8_t *destination, uint32_t value)
{
    destination[0] = (uint8_t)value;
    destination[1] = (uint8_t)(value >> 8u);
    destination[2] = (uint8_t)(value >> 16u);
    destination[3] = (uint8_t)(value >> 24u);
}

static void build_dabi64_image(uint32_t flags)
{
    test_elf64_header header;
    test_elf64_phdr note_segment = {0};
    const size_t note_offset = 0x1800u;
    uint8_t *note = image + note_offset;

    build_image(flags);
    memcpy(&header, image, sizeof(header));
    header.ident[7] = DUCKBOOT_ELF64_DABI64_OSABI;
    header.program_count = 2u;
    memcpy(image, &header, sizeof(header));

    note_segment.type = 4u; /* PT_NOTE */
    note_segment.flags = DUCKBOOT_ELF64_PF_R;
    note_segment.offset = note_offset;
    note_segment.file_size = 36u;
    note_segment.memory_size = 36u;
    note_segment.alignment = 4u;
    memcpy(image + sizeof(header) + sizeof(test_elf64_phdr),
           &note_segment, sizeof(note_segment));

    put_u32(note, 7u);  /* namesz, including the NUL */
    put_u32(note + 4u, 16u);
    put_u32(note + 8u, DUCKBOOT_ELF64_DABI64_NOTE_TYPE);
    memcpy(note + 12u, "DUCKOS", 6u);
    note[18] = 0u;
    note[19] = 0u;     /* 4-byte padded name */
    put_u32(note + 20u, DUCKBOOT_ELF64_DABI64_MAJOR);
    put_u32(note + 24u, DUCKBOOT_ELF64_DABI64_MINOR);
    put_u32(note + 28u, DUCKBOOT_ELF64_DABI64_ARCH_X86_64);
    put_u32(note + 32u, 0u);
}

static void test_accepts_exact_dabi64_note(void)
{
    duckboot_elf_image parsed = {0};
    build_dabi64_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_X);
    assert(duckboot_elf64_inspect_dabi64(image, sizeof(image), &parsed) ==
           DUCKBOOT_ELF_OK);
    assert(parsed.osabi == DUCKBOOT_ELF64_DABI64_OSABI);
    assert(parsed.abi_major == DUCKBOOT_ELF64_DABI64_MAJOR);
    assert(parsed.abi_minor == DUCKBOOT_ELF64_DABI64_MINOR);
    assert(parsed.abi_arch == DUCKBOOT_ELF64_DABI64_ARCH_X86_64);
    assert(parsed.abi_features == 0u);
}

static void test_rejects_missing_dabi64_note(void)
{
    duckboot_elf_image parsed = {0};
    build_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_X);
    image[7] = DUCKBOOT_ELF64_DABI64_OSABI;
    assert(duckboot_elf64_inspect_dabi64(image, sizeof(image), &parsed) ==
           DUCKBOOT_ELF_ABI_REQUIRED);
}

static void test_rejects_wrong_osabi(void)
{
    duckboot_elf_image parsed = {0};
    build_dabi64_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_X);
    image[7] = 0u;
    assert(duckboot_elf64_inspect_dabi64(image, sizeof(image), &parsed) ==
           DUCKBOOT_ELF_ABI_MISMATCH);
}

static void test_rejects_incompatible_dabi64_version(void)
{
    duckboot_elf_image parsed = {0};
    build_dabi64_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_X);
    put_u32(image + 0x1800u + 20u, DUCKBOOT_ELF64_DABI64_MAJOR + 1u);
    assert(duckboot_elf64_inspect_dabi64(image, sizeof(image), &parsed) ==
           DUCKBOOT_ELF_ABI_MISMATCH);
}

static void test_rejects_truncated_dabi64_note(void)
{
    duckboot_elf_image parsed = {0};
    build_dabi64_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_X);
    test_elf64_phdr note_segment;
    const size_t note_header_offset =
        sizeof(test_elf64_header) + sizeof(test_elf64_phdr);
    memcpy(&note_segment, image + note_header_offset, sizeof(note_segment));
    note_segment.file_size = 20u;
    note_segment.memory_size = 20u;
    memcpy(image + note_header_offset, &note_segment, sizeof(note_segment));
    assert(duckboot_elf64_inspect_dabi64(image, sizeof(image), &parsed) ==
           DUCKBOOT_ELF_INVALID_NOTE);
}

static void test_accepts_bounded_rx_image(void)
{
    duckboot_elf_image parsed = {0};
    build_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_X);
    assert(duckboot_elf64_inspect(image, sizeof(image), &parsed) == DUCKBOOT_ELF_OK);
    assert(parsed.segment_count == 1u);
    assert(parsed.entry == UINT64_C(0x0000400000000000));
    assert(parsed.segments[0].file_size == 1u);
    assert(parsed.segments[0].memory_size == 0x1000u);
    assert((parsed.segments[0].flags & DUCKBOOT_ELF64_PF_X) != 0u);
}

static void test_rejects_writable_executable_image(void)
{
    duckboot_elf_image parsed = {0};
    build_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_W |
                DUCKBOOT_ELF64_PF_X);
    assert(duckboot_elf64_inspect(image, sizeof(image), &parsed) ==
           DUCKBOOT_ELF_WRITABLE_EXECUTABLE);
}

static void test_rejects_truncated_load_segment(void)
{
    duckboot_elf_image parsed = {0};
    build_image(DUCKBOOT_ELF64_PF_R | DUCKBOOT_ELF64_PF_X);
    assert(duckboot_elf64_inspect(image, 0x1000u, &parsed) ==
           DUCKBOOT_ELF_INVALID_SEGMENT);
}

int main(void)
{
    test_accepts_bounded_rx_image();
    test_accepts_exact_dabi64_note();
    test_rejects_missing_dabi64_note();
    test_rejects_wrong_osabi();
    test_rejects_incompatible_dabi64_version();
    test_rejects_truncated_dabi64_note();
    test_rejects_writable_executable_image();
    test_rejects_truncated_load_segment();
    puts("DuckBoot ELF64 PT_LOAD and DABI64 note tests passed");
    return 0;
}
