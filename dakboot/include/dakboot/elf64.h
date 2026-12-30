#ifndef DAKBOOT_ELF64_H
#define DAKBOOT_ELF64_H

#include <stddef.h>
#include <stdint.h>

#define DAKBOOT_ELF64_MAX_SEGMENTS 32u
#define DAKBOOT_ELF64_PAGE_SIZE 4096u
#define DAKBOOT_ELF64_PF_X 0x1u
#define DAKBOOT_ELF64_PF_W 0x2u
#define DAKBOOT_ELF64_PF_R 0x4u
#define DAKBOOT_ELF64_DABI64_OSABI 0xD5u
#define DAKBOOT_ELF64_DABI64_NOTE_TYPE UINT32_C(0x44414249)
#define DAKBOOT_ELF64_DABI64_MAJOR 1u
#define DAKBOOT_ELF64_DABI64_MINOR 0u
#define DAKBOOT_ELF64_DABI64_ARCH_X86_64 1u

typedef enum dakboot_elf_status {
    DAKBOOT_ELF_OK = 0,
    DAKBOOT_ELF_INVALID_ARGUMENT = -1,
    DAKBOOT_ELF_TRUNCATED = -2,
    DAKBOOT_ELF_BAD_MAGIC = -3,
    DAKBOOT_ELF_UNSUPPORTED_CLASS = -4,
    DAKBOOT_ELF_UNSUPPORTED_ENDIANNESS = -5,
    DAKBOOT_ELF_UNSUPPORTED_MACHINE = -6,
    DAKBOOT_ELF_UNSUPPORTED_TYPE = -7,
    DAKBOOT_ELF_INVALID_HEADER = -8,
    DAKBOOT_ELF_INVALID_PROGRAM_TABLE = -9,
    DAKBOOT_ELF_INVALID_SEGMENT = -10,
    DAKBOOT_ELF_TOO_MANY_SEGMENTS = -11,
    DAKBOOT_ELF_OVERLAPPING_SEGMENTS = -12,
    DAKBOOT_ELF_INVALID_ENTRY = -13,
    DAKBOOT_ELF_WRITABLE_EXECUTABLE = -14,
    DAKBOOT_ELF_ABI_REQUIRED = -15,
    DAKBOOT_ELF_ABI_MISMATCH = -16,
    DAKBOOT_ELF_INVALID_NOTE = -17
} dakboot_elf_status;

typedef struct dakboot_elf_segment {
    uint64_t file_offset;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint64_t alignment;
    uint32_t flags;
} dakboot_elf_segment;

typedef struct dakboot_elf_image {
    uint64_t entry;
    uint64_t physical_base;
    uint64_t physical_end;
    size_t segment_count;
    uint8_t osabi;
    uint8_t reserved0[3];
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t abi_arch;
    uint32_t abi_features;
    dakboot_elf_segment segments[DAKBOOT_ELF64_MAX_SEGMENTS];
} dakboot_elf_image;

dakboot_elf_status dakboot_elf64_inspect(
    const void *file_data,
    size_t file_size,
    dakboot_elf_image *image
);

dakboot_elf_status dakboot_elf64_inspect_dabi64(
    const void *file_data,
    size_t file_size,
    dakboot_elf_image *image
);

const char *dakboot_elf_status_name(dakboot_elf_status status);

#endif
