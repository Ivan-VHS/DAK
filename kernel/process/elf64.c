#include "elf64.h"

#include <string.h>

#define DAK_ELF64_CLASS_64 2u
#define DAK_ELF64_DATA_LSB 1u
#define DAK_ELF64_VERSION_CURRENT 1u
#define DAK_ELF64_TYPE_EXEC 2u
#define DAK_ELF64_MACHINE_X86_64 62u
#define DAK_ELF64_PROGRAM_LOAD 1u
#define DAK_ELF64_MIN_ALIGNMENT UINT64_C(4096)

typedef struct dak_elf64_header {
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
} dak_elf64_header;

typedef struct dak_elf64_program {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint64_t alignment;
} dak_elf64_program;

_Static_assert(sizeof(dak_elf64_header) == 64u, "ELF64 header layout changed");
_Static_assert(sizeof(dak_elf64_program) == 56u, "ELF64 program header layout changed");

static int add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) return 0;
    *result = left + right;
    return 1;
}

static int span_fits(uint64_t offset, uint64_t length, size_t file_size) {
    uint64_t end;
    return add_u64(offset, length, &end) && end <= (uint64_t)file_size;
}

dakboot_elf_status dakboot_elf64_inspect(
    const void *file,
    size_t file_size,
    dakboot_elf_image *image
) {
    const uint8_t *bytes = (const uint8_t *)file;
    dak_elf64_header header;

    if (file == NULL || image == NULL || file_size < sizeof(header)) {
        return DAKBOOT_ELF_INVALID_ARGUMENT;
    }
    memset(image, 0, sizeof(*image));
    memcpy(&header, bytes, sizeof(header));

    if (header.ident[0] != 0x7fu || header.ident[1] != (uint8_t)'E' ||
        header.ident[2] != (uint8_t)'L' || header.ident[3] != (uint8_t)'F') {
        return DAKBOOT_ELF_BAD_MAGIC;
    }
    if (header.ident[4] != DAK_ELF64_CLASS_64 ||
        header.ident[5] != DAK_ELF64_DATA_LSB ||
        header.ident[6] != DAK_ELF64_VERSION_CURRENT ||
        header.type != DAK_ELF64_TYPE_EXEC ||
        header.machine != DAK_ELF64_MACHINE_X86_64 ||
        header.version != DAK_ELF64_VERSION_CURRENT ||
        header.header_size != sizeof(header) ||
        header.program_entry_size != sizeof(dak_elf64_program) ||
        header.program_count == 0u) {
        return DAKBOOT_ELF_UNSUPPORTED_IMAGE;
    }
    if (header.program_count > 64u ||
        !span_fits(header.program_offset,
                   (uint64_t)header.program_count * sizeof(dak_elf64_program),
                   file_size)) {
        return DAKBOOT_ELF_MALFORMED;
    }

    uint64_t previous_end = 0u;
    int have_load_segment = 0;
    int entry_is_executable = 0;

    for (uint32_t index = 0u; index < header.program_count; ++index) {
        dak_elf64_program program;
        const uint64_t offset = header.program_offset +
            (uint64_t)index * sizeof(program);
        memcpy(&program, bytes + (size_t)offset, sizeof(program));
        if (program.type != DAK_ELF64_PROGRAM_LOAD) continue;

        if (image->segment_count == DAKBOOT_ELF64_MAX_LOAD_SEGMENTS) {
            memset(image, 0, sizeof(*image));
            return DAKBOOT_ELF_TOO_MANY_SEGMENTS;
        }
        uint64_t virtual_end;
        uint64_t file_end;
        if (program.memory_size == 0u ||
            program.file_size > program.memory_size ||
            !span_fits(program.offset, program.file_size, file_size) ||
            !add_u64(program.virtual_address, program.memory_size, &virtual_end) ||
            !add_u64(program.offset, program.file_size, &file_end) ||
            program.virtual_address % DAK_ELF64_MIN_ALIGNMENT != 0u ||
            program.offset % DAK_ELF64_MIN_ALIGNMENT != 0u ||
            (program.alignment != 0u && program.alignment != 1u &&
             program.alignment != DAK_ELF64_MIN_ALIGNMENT) ||
            (program.flags & ~(DAKBOOT_ELF64_PF_R |
                               DAKBOOT_ELF64_PF_W |
                               DAKBOOT_ELF64_PF_X)) != 0u ||
            (program.flags & (DAKBOOT_ELF64_PF_W | DAKBOOT_ELF64_PF_X)) ==
                (DAKBOOT_ELF64_PF_W | DAKBOOT_ELF64_PF_X) ||
            (have_load_segment != 0 && program.virtual_address < previous_end)) {
            memset(image, 0, sizeof(*image));
            return DAKBOOT_ELF_MALFORMED;
        }

        dakboot_elf_segment *segment = &image->segments[image->segment_count++];
        segment->file_offset = program.offset;
        segment->virtual_address = program.virtual_address;
        segment->file_size = program.file_size;
        segment->memory_size = program.memory_size;
        segment->flags = program.flags;
        segment->reserved = 0u;

        if ((program.flags & DAKBOOT_ELF64_PF_X) != 0u &&
            header.entry >= program.virtual_address &&
            header.entry < virtual_end) {
            entry_is_executable = 1;
        }
        previous_end = virtual_end;
        have_load_segment = 1;
        (void)file_end;
    }

    if (image->segment_count == 0u || entry_is_executable == 0) {
        memset(image, 0, sizeof(*image));
        return DAKBOOT_ELF_NO_EXECUTABLE_ENTRY;
    }
    image->entry = header.entry;
    return DAKBOOT_ELF_OK;
}
