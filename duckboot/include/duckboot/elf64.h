#ifndef DUCKBOOT_ELF64_H
#define DUCKBOOT_ELF64_H

#include <stddef.h>
#include <stdint.h>

#define DUCKBOOT_ELF64_MAX_SEGMENTS 32u
#define DUCKBOOT_ELF64_PAGE_SIZE 4096u
#define DUCKBOOT_ELF64_PF_X 0x1u
#define DUCKBOOT_ELF64_PF_W 0x2u
#define DUCKBOOT_ELF64_PF_R 0x4u
#define DUCKBOOT_ELF64_DABI64_OSABI 0xD5u
#define DUCKBOOT_ELF64_DABI64_NOTE_TYPE UINT32_C(0x44414249)
#define DUCKBOOT_ELF64_DABI64_NOTE_NAME "DUCKOS"
#define DUCKBOOT_ELF64_DABI64_MAJOR 1u
#define DUCKBOOT_ELF64_DABI64_MINOR 0u
#define DUCKBOOT_ELF64_DABI64_ARCH_X86_64 1u

typedef enum duckboot_elf_status {
    DUCKBOOT_ELF_OK = 0,
    DUCKBOOT_ELF_INVALID_ARGUMENT = -1,
    DUCKBOOT_ELF_TRUNCATED = -2,
    DUCKBOOT_ELF_BAD_MAGIC = -3,
    DUCKBOOT_ELF_UNSUPPORTED_CLASS = -4,
    DUCKBOOT_ELF_UNSUPPORTED_ENDIANNESS = -5,
    DUCKBOOT_ELF_UNSUPPORTED_MACHINE = -6,
    DUCKBOOT_ELF_UNSUPPORTED_TYPE = -7,
    DUCKBOOT_ELF_INVALID_HEADER = -8,
    DUCKBOOT_ELF_INVALID_PROGRAM_TABLE = -9,
    DUCKBOOT_ELF_INVALID_SEGMENT = -10,
    DUCKBOOT_ELF_TOO_MANY_SEGMENTS = -11,
    DUCKBOOT_ELF_OVERLAPPING_SEGMENTS = -12,
    DUCKBOOT_ELF_INVALID_ENTRY = -13,
    DUCKBOOT_ELF_WRITABLE_EXECUTABLE = -14,
    DUCKBOOT_ELF_ABI_REQUIRED = -15,
    DUCKBOOT_ELF_ABI_MISMATCH = -16,
    DUCKBOOT_ELF_INVALID_NOTE = -17
} duckboot_elf_status;

typedef struct duckboot_elf_segment {
    uint64_t file_offset;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint64_t alignment;
    uint32_t flags;
} duckboot_elf_segment;

typedef struct duckboot_elf_image {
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
    duckboot_elf_segment segments[DUCKBOOT_ELF64_MAX_SEGMENTS];
} duckboot_elf_image;

duckboot_elf_status duckboot_elf64_inspect(
    const void *file_data,
    size_t file_size,
    duckboot_elf_image *image
);

/* Strict executable admission for DABI64 v1 user processes. Requires
   EI_OSABI=0xD5 and one PT_NOTE record named DUCKOS with the exact v1
   major/minor/architecture/features descriptor. */
duckboot_elf_status duckboot_elf64_inspect_dabi64(
    const void *file_data,
    size_t file_size,
    duckboot_elf_image *image
);

const char *duckboot_elf_status_name(duckboot_elf_status status);

#endif
