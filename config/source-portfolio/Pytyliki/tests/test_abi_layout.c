#include "abi_layout.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    uint8_t tag;
    uint32_t counter;
    uint16_t flags;
} abi_probe;

PL_ABI_STATIC_ASSERT(PL_ABI_SIZEOF(abi_probe) == 12u, "x86_64 SysV probe size");
PL_ABI_STATIC_ASSERT(PL_ABI_ALIGNOF(abi_probe) == 4u, "x86_64 SysV probe alignment");
PL_ABI_STATIC_ASSERT(PL_ABI_OFFSETOF(abi_probe, counter) == 4u, "counter offset");

static void test_scalar_and_array_contract(void) {
    pl_abi_type_layout scalar = {0u, 0u};
    pl_abi_type_layout array = {0u, 0u};
    assert(pl_abi_scalar_layout(4u, 4u, &scalar) == PL_ABI_LAYOUT_OK);
    assert(pl_abi_sizeof(&scalar) == 4u);
    assert(pl_abi_alignof(&scalar) == 4u);
    assert(pl_abi_array_layout(scalar.size, scalar.alignment, 5u, &array) == PL_ABI_LAYOUT_OK);
    assert(array.size == 20u && array.alignment == 4u);
    assert(pl_abi_array_layout(4u, 4u, 0u, &array) == PL_ABI_LAYOUT_INVALID_ARGUMENT);
}

static void test_struct_natural_layout(void) {
    const pl_abi_field fields[] = {
        {"tag", 1u, 1u, 0u, 0u},
        {"counter", 4u, 4u, 0u, 0u},
        {"flags", 2u, 2u, 0u, 0u}
    };
    pl_abi_aggregate_layout layout;
    uint64_t offset = UINT64_MAX;
    assert(pl_abi_struct_layout(fields, 3u, 0u, 0u, &layout) == PL_ABI_LAYOUT_OK);
    assert(layout.fields[0].offset == 0u);
    assert(layout.fields[1].offset == 4u);
    assert(layout.fields[2].offset == 8u);
    assert(layout.size == 12u && layout.alignment == 4u);
    assert(pl_abi_offsetof(&layout, "counter", &offset) == PL_ABI_LAYOUT_OK);
    assert(offset == 4u);
    assert(pl_abi_offsetof(&layout, "absent", &offset) == PL_ABI_LAYOUT_NOT_FOUND);
    assert(strcmp(pl_abi_layout_status_code(PL_ABI_LAYOUT_NOT_FOUND), "KREM-ABI-E007") == 0);
}

static void test_struct_packed_layout(void) {
    const pl_abi_field fields[] = {
        {"tag", 1u, 1u, 0u, 0u},
        {"counter", 4u, 4u, 0u, 0u},
        {"flags", 2u, 2u, 0u, 0u}
    };
    pl_abi_aggregate_layout layout;
    assert(pl_abi_struct_layout(fields, 3u, 1u, 0u, &layout) == PL_ABI_LAYOUT_OK);
    assert(layout.fields[0].offset == 0u);
    assert(layout.fields[1].offset == 1u);
    assert(layout.fields[2].offset == 5u);
    assert(layout.size == 7u && layout.alignment == 1u);
}

static void test_explicit_offset_layout(void) {
    const pl_abi_field fields[] = {
        {"tag", 1u, 1u, 0u, 0u},
        {"reserved", 3u, 1u, 0u, 0u},
        {"counter", 4u, 4u, 8u, 1u}
    };
    pl_abi_aggregate_layout layout;
    assert(pl_abi_struct_layout(fields, 3u, 0u, 0u, &layout) == PL_ABI_LAYOUT_OK);
    assert(layout.fields[2].offset == 8u);
    assert(layout.size == 12u && layout.alignment == 4u);
}

static void test_union_layout(void) {
    const pl_abi_field fields[] = {
        {"byte_value", 1u, 1u, 0u, 0u},
        {"word_value", 8u, 8u, 0u, 0u}
    };
    pl_abi_aggregate_layout layout;
    assert(pl_abi_union_layout(fields, 2u, 0u, 0u, &layout) == PL_ABI_LAYOUT_OK);
    assert(layout.fields[0].offset == 0u && layout.fields[1].offset == 0u);
    assert(layout.size == 8u && layout.alignment == 8u);
}

static void test_rejects_overlap_and_misalignment(void) {
    const pl_abi_field overlap[] = {
        {"first", 1u, 1u, 0u, 0u},
        {"second", 4u, 4u, 0u, 1u}
    };
    const pl_abi_field misaligned[] = {
        {"first", 1u, 1u, 0u, 0u},
        {"second", 4u, 4u, 2u, 1u}
    };
    pl_abi_aggregate_layout layout;
    pl_abi_layout_status status;
    status = pl_abi_struct_layout(overlap, 2u, 0u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_OVERLAP);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E004") == 0);
    status = pl_abi_struct_layout(misaligned, 2u, 0u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_MISALIGNED_OFFSET);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E005") == 0);
}

static void test_rejects_duplicate_names_and_bad_alignment(void) {
    const pl_abi_field duplicate[] = {
        {"same", 1u, 1u, 0u, 0u},
        {"same", 1u, 1u, 0u, 0u}
    };
    const pl_abi_field under_aligned[] = {
        {"wide", 4u, 4u, 0u, 0u}
    };
    pl_abi_type_layout scalar;
    pl_abi_aggregate_layout layout;
    pl_abi_layout_status status;
    status = pl_abi_struct_layout(duplicate, 2u, 0u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_DUPLICATE_FIELD);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E006") == 0);
    status = pl_abi_scalar_layout(4u, 3u, &scalar);
    assert(status == PL_ABI_LAYOUT_INVALID_ALIGNMENT);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E002") == 0);
    status = pl_abi_struct_layout(under_aligned, 1u, 0u, 2u, &layout);
    assert(status == PL_ABI_LAYOUT_INVALID_ALIGNMENT);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E002") == 0);
}

static void test_rejects_invalid_element_stride(void) {
    const pl_abi_field invalid_field[] = {
        {"bad_stride", 3u, 4u, 0u, 0u}
    };
    pl_abi_type_layout layout;
    pl_abi_aggregate_layout aggregate;
    pl_abi_layout_status status;
    status = pl_abi_scalar_layout(3u, 4u, &layout);
    assert(status == PL_ABI_LAYOUT_INVALID_ARGUMENT);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E001") == 0);
    status = pl_abi_array_layout(3u, 4u, 2u, &layout);
    assert(status == PL_ABI_LAYOUT_INVALID_ARGUMENT);
    status = pl_abi_struct_layout(invalid_field, 1u, 0u, 0u, &aggregate);
    assert(status == PL_ABI_LAYOUT_INVALID_ARGUMENT);
}

static void test_rejects_size_overflow(void) {
    pl_abi_type_layout layout;
    pl_abi_layout_status status = pl_abi_array_layout(2u, 2u, UINT64_MAX, &layout);
    assert(status == PL_ABI_LAYOUT_OVERFLOW);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E003") == 0);
}

static void test_rejects_invalid_aggregate_options_and_capacity(void) {
    const pl_abi_field one_field[] = {
        {"one", 1u, 1u, 0u, 0u}
    };
    const pl_abi_field long_name[] = {
        {"12345678901234567890123456789012", 1u, 1u, 0u, 0u}
    };
    const pl_abi_field too_many[PL_ABI_LAYOUT_MAX_FIELDS + 1u] = {{0}};
    pl_abi_aggregate_layout layout;
    pl_abi_layout_status status;
    status = pl_abi_struct_layout(one_field, 0u, 0u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_INVALID_ARGUMENT);
    status = pl_abi_struct_layout(one_field, 1u, 3u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_INVALID_ALIGNMENT);
    status = pl_abi_struct_layout(long_name, 1u, 0u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_CAPACITY_EXCEEDED);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E008") == 0);
    status = pl_abi_struct_layout(too_many, PL_ABI_LAYOUT_MAX_FIELDS + 1u, 0u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_CAPACITY_EXCEEDED);
}

static void test_union_rejects_explicit_member_offsets(void) {
    const pl_abi_field fields[] = {
        {"value", 4u, 4u, 4u, 1u}
    };
    pl_abi_aggregate_layout layout;
    pl_abi_layout_status status = pl_abi_union_layout(fields, 1u, 0u, 0u, &layout);
    assert(status == PL_ABI_LAYOUT_INVALID_ARGUMENT);
    assert(strcmp(pl_abi_layout_status_code(status), "KREM-ABI-E001") == 0);
}

static void test_sizeof_alignof_offsetof_macros(void) {
    assert(PL_ABI_SIZEOF(abi_probe) == 12u);
    assert(PL_ABI_ALIGNOF(abi_probe) == 4u);
    assert(PL_ABI_OFFSETOF(abi_probe, counter) == 4u);
    assert(strcmp(pl_abi_layout_status_code(PL_ABI_LAYOUT_MISALIGNED_OFFSET),
                  "KREM-ABI-E005") == 0);
}

int main(void) {
    test_scalar_and_array_contract();
    test_struct_natural_layout();
    test_struct_packed_layout();
    test_explicit_offset_layout();
    test_union_layout();
    test_rejects_overlap_and_misalignment();
    test_rejects_duplicate_names_and_bad_alignment();
    test_rejects_invalid_element_stride();
    test_rejects_size_overflow();
    test_rejects_invalid_aggregate_options_and_capacity();
    test_union_rejects_explicit_member_offsets();
    test_sizeof_alignof_offsetof_macros();
    return 0;
}
