#ifndef DAK_ELF64_LOADER_H
#define DAK_ELF64_LOADER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ELF64_LOADER_ABI 1u
#define DAK_ELF64_MAX_SEGMENTS 64u
#define DAK_ELF64_USER_MIN UINT64_C(0x0000000000010000)
#define DAK_ELF64_USER_MAX UINT64_C(0x00007ffffffff000)
#define DAK_ELF64_MAX_IMAGE_MEMORY UINT64_C(0x10000000)

#define DAK_ELF64_SEGMENT_READ  UINT32_C(4)
#define DAK_ELF64_SEGMENT_WRITE UINT32_C(2)
#define DAK_ELF64_SEGMENT_EXEC  UINT32_C(1)

typedef enum dak_elf64_status {
    DAK_ELF64_OK = 0,
    DAK_ELF64_INVALID_ARGUMENT = 1,
    DAK_ELF64_BAD_MAGIC = 2,
    DAK_ELF64_UNSUPPORTED_CLASS = 3,
    DAK_ELF64_UNSUPPORTED_ENDIAN = 4,
    DAK_ELF64_BAD_HEADER = 5,
    DAK_ELF64_BOUNDS = 6,
    DAK_ELF64_OVERFLOW = 7,
    DAK_ELF64_UNSUPPORTED_IMAGE = 8,
    DAK_ELF64_UNSUPPORTED_SEGMENT = 9,
    DAK_ELF64_WRITE_EXECUTE = 10,
    DAK_ELF64_SEGMENT_OVERLAP = 11,
    DAK_ELF64_ENTRY_NOT_EXECUTABLE = 12,
    DAK_ELF64_TOO_MANY_SEGMENTS = 13,
    DAK_ELF64_LOAD_CALLBACK_FAILED = 14
} dak_elf64_status;

typedef struct dak_elf64_segment_v1 {
    uint64_t file_offset;
    uint64_t virtual_address;
    uint64_t file_size;
    uint64_t memory_size;
    uint64_t alignment;
    uint32_t flags;
    uint32_t reserved;
} dak_elf64_segment_v1;

typedef struct dak_elf64_load_plan_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t entry_point;
    uint64_t total_memory_bytes;
    uint32_t segment_count;
    uint32_t reserved;
    dak_elf64_segment_v1 segments[DAK_ELF64_MAX_SEGMENTS];
} dak_elf64_load_plan_v1;

typedef dak_elf64_status (*dak_elf64_begin_fn)(
    void *context,
    uint64_t entry_point,
    uint64_t total_memory_bytes
);
/* map_segment receives page-rounded, non-overlapping virtual mappings. */
typedef dak_elf64_status (*dak_elf64_map_fn)(
    void *context,
    uint64_t virtual_address,
    uint64_t memory_size,
    uint32_t permissions
);
typedef dak_elf64_status (*dak_elf64_copy_fn)(
    void *context,
    uint64_t virtual_address,
    const uint8_t *source,
    size_t bytes
);
typedef dak_elf64_status (*dak_elf64_zero_fn)(
    void *context,
    uint64_t virtual_address,
    uint64_t bytes
);
typedef dak_elf64_status (*dak_elf64_commit_fn)(
    void *context,
    uint64_t entry_point
);
typedef void (*dak_elf64_rollback_fn)(void *context);

typedef struct dak_elf64_loader_ops_v1 {
    uint32_t struct_size;
    uint32_t version;
    dak_elf64_begin_fn begin;
    dak_elf64_map_fn map_segment;
    dak_elf64_copy_fn copy_segment;
    dak_elf64_zero_fn zero_segment;
    dak_elf64_commit_fn commit;
    dak_elf64_rollback_fn rollback;
} dak_elf64_loader_ops_v1;

dak_elf64_status dak_elf64_validate_static_x86_64(
    const uint8_t *image,
    size_t image_bytes,
    dak_elf64_load_plan_v1 *out_plan
);

dak_elf64_status dak_elf64_load_static_x86_64(
    const uint8_t *image,
    size_t image_bytes,
    const dak_elf64_loader_ops_v1 *operations,
    void *context,
    dak_elf64_load_plan_v1 *out_plan
);

const char *dak_elf64_status_name(dak_elf64_status status);

#ifdef __cplusplus
}
#endif

#endif
