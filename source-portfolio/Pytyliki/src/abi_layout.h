#ifndef PYTYLIKI_ABI_LAYOUT_H
#define PYTYLIKI_ABI_LAYOUT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_ABI_LAYOUT_MAX_FIELDS 64u
#define PL_ABI_FIELD_NAME_MAX 32u
#define PL_ABI_MAX_ALIGNMENT 16u

typedef enum {
    PL_ABI_LAYOUT_OK = 0,
    PL_ABI_LAYOUT_INVALID_ARGUMENT,
    PL_ABI_LAYOUT_INVALID_ALIGNMENT,
    PL_ABI_LAYOUT_OVERFLOW,
    PL_ABI_LAYOUT_OVERLAP,
    PL_ABI_LAYOUT_MISALIGNED_OFFSET,
    PL_ABI_LAYOUT_DUPLICATE_FIELD,
    PL_ABI_LAYOUT_NOT_FOUND,
    PL_ABI_LAYOUT_CAPACITY_EXCEEDED
} pl_abi_layout_status;

typedef struct {
    uint64_t size;
    uint32_t alignment;
} pl_abi_type_layout;

typedef struct {
    const char *name;
    uint64_t size;
    uint32_t alignment;
    uint64_t offset;
    uint8_t has_explicit_offset;
} pl_abi_field;

typedef struct {
    char name[PL_ABI_FIELD_NAME_MAX];
    uint64_t offset;
    uint64_t size;
    uint32_t alignment;
} pl_abi_field_layout;

typedef struct {
    uint64_t size;
    uint32_t alignment;
    size_t field_count;
    pl_abi_field_layout fields[PL_ABI_LAYOUT_MAX_FIELDS];
} pl_abi_aggregate_layout;

const char *pl_abi_layout_status_code(pl_abi_layout_status status);

pl_abi_layout_status pl_abi_scalar_layout(uint64_t size, uint32_t alignment,
                                          pl_abi_type_layout *out_layout);
pl_abi_layout_status pl_abi_array_layout(uint64_t element_size,
                                         uint32_t element_alignment,
                                         uint64_t count,
                                         pl_abi_type_layout *out_layout);
pl_abi_layout_status pl_abi_struct_layout(const pl_abi_field *fields,
                                          size_t field_count,
                                          uint32_t packing,
                                          uint32_t explicit_alignment,
                                          pl_abi_aggregate_layout *out_layout);
pl_abi_layout_status pl_abi_union_layout(const pl_abi_field *fields,
                                         size_t field_count,
                                         uint32_t packing,
                                         uint32_t explicit_alignment,
                                         pl_abi_aggregate_layout *out_layout);

uint64_t pl_abi_sizeof(const pl_abi_type_layout *layout);
uint32_t pl_abi_alignof(const pl_abi_type_layout *layout);
pl_abi_layout_status pl_abi_offsetof(const pl_abi_aggregate_layout *layout,
                                     const char *field_name,
                                     uint64_t *out_offset);

#ifdef __cplusplus
}
#define PL_ABI_ALIGNOF(type) alignof(type)
#define PL_ABI_STATIC_ASSERT(condition, message) static_assert((condition), message)
#else
#define PL_ABI_ALIGNOF(type) _Alignof(type)
#define PL_ABI_STATIC_ASSERT(condition, message) _Static_assert((condition), message)
#endif

#define PL_ABI_SIZEOF(type) sizeof(type)
#define PL_ABI_OFFSETOF(type, member) offsetof(type, member)

#endif
