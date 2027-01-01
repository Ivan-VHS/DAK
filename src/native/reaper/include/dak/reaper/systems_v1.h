#ifndef DAK_REAPER_SYSTEMS_V1_H
#define DAK_REAPER_SYSTEMS_V1_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_REAPER_SYSTEMS_ABI_V1 1u
#define DAK_REAPER_MAX_TYPES 4096u
#define DAK_REAPER_MAX_FIELDS 128u
#define DAK_REAPER_MAX_ALIGNMENT 4096u
#define DAK_REAPER_USER_LIMIT UINT64_C(0x40000000)
#define DAK_REAPER_MAX_TRANSFER UINT64_C(65536)
#define DAK_REAPER_MAX_PATH UINT64_C(255)

/* Stable type IDs are assigned by a module's canonical type table. */
typedef enum DakReaperTypeKindV1 {
    DAK_REAPER_TYPE_UNIT = 1,
    DAK_REAPER_TYPE_BOOL,
    DAK_REAPER_TYPE_I8,
    DAK_REAPER_TYPE_U8,
    DAK_REAPER_TYPE_I16,
    DAK_REAPER_TYPE_U16,
    DAK_REAPER_TYPE_I32,
    DAK_REAPER_TYPE_U32,
    DAK_REAPER_TYPE_I64,
    DAK_REAPER_TYPE_U64,
    DAK_REAPER_TYPE_ISIZE,
    DAK_REAPER_TYPE_USIZE,
    DAK_REAPER_TYPE_POINTER,
    DAK_REAPER_TYPE_ARRAY,
    DAK_REAPER_TYPE_SLICE,
    DAK_REAPER_TYPE_STRUCT,
    DAK_REAPER_TYPE_ENUM,
    DAK_REAPER_TYPE_HANDLE
} DakReaperTypeKindV1;

enum {
    DAK_REAPER_TYPE_F_PACKED = UINT32_C(1) << 0,
    DAK_REAPER_TYPE_F_OPAQUE = UINT32_C(1) << 1,
    DAK_REAPER_FIELD_F_UNALIGNED = UINT32_C(1) << 0,
    DAK_REAPER_FIELD_F_MUTABLE = UINT32_C(1) << 1,
    DAK_REAPER_FIELD_F_ATOMIC = UINT32_C(1) << 2
};

typedef struct DakReaperFieldV1 {
    const char *name;
    uint32_t type_id;
    uint32_t flags;
    uint64_t offset;
    uint64_t size;
    uint32_t alignment;
    uint32_t reserved;
} DakReaperFieldV1;

typedef struct DakReaperTypeV1 {
    uint32_t type_id;
    uint32_t kind;
    const char *name;
    uint64_t size;
    uint32_t alignment;
    uint32_t flags;
    uint32_t element_type_id;
    uint32_t element_count;
    const DakReaperFieldV1 *fields;
    uint32_t field_count;
    const int64_t *enum_values;
    uint32_t enum_count;
} DakReaperTypeV1;

typedef enum DakReaperSystemsStatusV1 {
    DAK_REAPER_SYSTEMS_OK = 0,
    DAK_REAPER_SYSTEMS_INVALID_ARGUMENT = 1,
    DAK_REAPER_SYSTEMS_UNSUPPORTED_ABI = 2,
    DAK_REAPER_SYSTEMS_INVALID_TYPE = 3,
    DAK_REAPER_SYSTEMS_DUPLICATE_ID = 4,
    DAK_REAPER_SYSTEMS_UNKNOWN_TYPE = 5,
    DAK_REAPER_SYSTEMS_INVALID_LAYOUT = 6,
    DAK_REAPER_SYSTEMS_RECURSIVE_VALUE_TYPE = 7,
    DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION = 8,
    DAK_REAPER_SYSTEMS_MEMORY_ACCESS_DENIED = 9,
    DAK_REAPER_SYSTEMS_UNKNOWN_SYSCALL = 10,
    DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS = 11,
    DAK_REAPER_SYSTEMS_SYSCALL_LIMIT = 12
} DakReaperSystemsStatusV1;

/*
 * Validates a complete module type table. All aggregate layouts are explicit;
 * pointer/slice edges do not create by-value recursion. This validates
 * compiler/module metadata only, not arbitrary user pointers or mapped memory.
 */
DakReaperSystemsStatusV1 dak_reaper_types_validate_v1(
    const DakReaperTypeV1 *types,
    size_t type_count
);

typedef enum DakReaperAddressSpaceV1 {
    DAK_REAPER_ADDRESS_KERNEL = 1,
    DAK_REAPER_ADDRESS_USER = 2,
    DAK_REAPER_ADDRESS_DEVICE = 3,
    DAK_REAPER_ADDRESS_PHYSICAL = 4
} DakReaperAddressSpaceV1;

typedef enum DakReaperMemoryKindV1 {
    DAK_REAPER_MEMORY_HEAP = 1,
    DAK_REAPER_MEMORY_STACK = 2,
    DAK_REAPER_MEMORY_STATIC = 3,
    DAK_REAPER_MEMORY_SHARED = 4,
    DAK_REAPER_MEMORY_DMA = 5,
    DAK_REAPER_MEMORY_MMIO = 6
} DakReaperMemoryKindV1;

typedef enum DakReaperOwnershipV1 {
    DAK_REAPER_OWNERSHIP_BORROWED = 1,
    DAK_REAPER_OWNERSHIP_OWNED = 2,
    DAK_REAPER_OWNERSHIP_SHARED = 3,
    DAK_REAPER_OWNERSHIP_PINNED = 4
} DakReaperOwnershipV1;

enum {
    DAK_REAPER_MEMORY_READ = UINT32_C(1) << 0,
    DAK_REAPER_MEMORY_WRITE = UINT32_C(1) << 1,
    DAK_REAPER_MEMORY_EXEC = UINT32_C(1) << 2
};

typedef struct DakReaperMemoryRegionV1 {
    uint64_t base;
    uint64_t length;
    uint64_t generation;
    uint32_t alignment;
    uint32_t permissions;
    uint32_t address_space;
    uint32_t memory_kind;
    uint32_t ownership;
    uint32_t reserved;
} DakReaperMemoryRegionV1;

/* Descriptor checks only; it does not establish that base is mapped. */
DakReaperSystemsStatusV1 dak_reaper_memory_region_validate_v1(
    const DakReaperMemoryRegionV1 *region
);
DakReaperSystemsStatusV1 dak_reaper_memory_access_validate_v1(
    const DakReaperMemoryRegionV1 *region,
    uint64_t offset,
    uint64_t length,
    uint32_t required_permissions
);

typedef enum DakReaperSyscallV1 {
    DAK_REAPER_SYSCALL_WRITE = 1,
    DAK_REAPER_SYSCALL_READ = 2,
    DAK_REAPER_SYSCALL_OPEN = 3,
    DAK_REAPER_SYSCALL_CLOSE = 4,
    DAK_REAPER_SYSCALL_YIELD = 5
} DakReaperSyscallV1;

typedef struct DakReaperSyscallRequestV1 {
    uint32_t abi_version;
    uint32_t syscall_number;
    uint32_t argument_count;
    uint32_t flags;
    uint64_t arguments[6];
} DakReaperSyscallRequestV1;

/* Mirrors the currently implemented x86-64 DAK syscall table (int 0x80).
 * It is distinct from the Reaper DABI64 function-entry convention (R10/R11).
 */
DakReaperSystemsStatusV1 dak_reaper_syscall_validate_v1(
    const DakReaperSyscallRequestV1 *request
);

const char *dak_reaper_systems_status_name_v1(DakReaperSystemsStatusV1 status);

#ifdef __cplusplus
}
#endif

#endif
