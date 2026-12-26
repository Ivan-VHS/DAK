#ifndef DAK_KERNEL_PROCESS_ELF64_H
#define DAK_KERNEL_PROCESS_ELF64_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAKBOOT_ELF64_MAX_LOAD_SEGMENTS 8u
#define DAKBOOT_ELF64_PF_X UINT32_C(1)
#define DAKBOOT_ELF64_PF_W UINT32_C(2)
#define DAKBOOT_ELF64_PF_R UINT32_C(4)

typedef enum dakboot_elf_status {
    DAKBOOT_ELF_OK = 0,
    DAKBOOT_ELF_INVALID_ARGUMENT = -1,
    DAKBOOT_ELF_BAD_MAGIC = -2,
    DAKBOOT_ELF_UNSUPPORTED_IMAGE = -3,
    DAKBOOT_ELF_MALFORMED = -4,
    DAKBOOT_ELF_TOO_MANY_SEGMENTS = -5,
    DAKBOOT_ELF_NO_EXECUTABLE_ENTRY = -6
} dakboot_elf_status;

typedef struct dakboot_elf_segment {
    uint64_t file_offset;
    uint64_t virtual_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint32_t flags;
    uint32_t reserved;
} dakboot_elf_segment;

typedef struct dakboot_elf_image {
    uint64_t entry;
    uint32_t segment_count;
    uint32_t reserved;
    dakboot_elf_segment segments[DAKBOOT_ELF64_MAX_LOAD_SEGMENTS];
} dakboot_elf_image;

/* Validates a bounded x86-64 ET_EXEC image and copies its PT_LOAD metadata. */
dakboot_elf_status dakboot_elf64_inspect(
    const void *file,
    size_t file_size,
    dakboot_elf_image *image
);

#ifdef __cplusplus
}
#endif

#endif
