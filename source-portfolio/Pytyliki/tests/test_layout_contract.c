#include "layout_contract.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static pl_layout_field_v1 field(const char *name, uint64_t offset,
                                uint64_t size, uint32_t alignment) {
    pl_layout_field_v1 result;
    memset(&result, 0, sizeof(result));
    result.struct_size = (uint32_t)sizeof(result);
    result.abi_version = PL_LAYOUT_ABI_VERSION;
    (void)snprintf(result.name, sizeof(result.name), "%s", name);
    result.offset = offset;
    result.size = size;
    result.alignment = alignment;
    return result;
}

static pl_layout_type_v1 type(uint32_t kind, uint64_t size,
                              uint32_t alignment) {
    pl_layout_type_v1 result;
    memset(&result, 0, sizeof(result));
    result.struct_size = (uint32_t)sizeof(result);
    result.abi_version = PL_LAYOUT_ABI_VERSION;
    result.kind = kind;
    result.size = size;
    result.alignment = alignment;
    return result;
}

static pl_layout_status validate(pl_layout_type_v1 *value,
                                 pl_layout_error_v1 *error) {
    pl_layout_error_init(error);
    return pl_layout_contract_validate(value, error);
}

static void test_scalar_and_array(void) {
    pl_layout_error_v1 error;
    pl_layout_type_v1 scalar = type(PL_LAYOUT_SCALAR, 8u, 8u);
    pl_layout_type_v1 array = type(PL_LAYOUT_ARRAY, 6u, 2u);
    array.element_size = 2u;
    array.element_count = 3u;
    array.element_alignment = 2u;
    assert(validate(&scalar, &error) == PL_LAYOUT_OK);
    assert(validate(&array, &error) == PL_LAYOUT_OK);

    array.element_count = UINT64_MAX;
    assert(validate(&array, &error) == PL_LAYOUT_OVERFLOW);
    assert(error.field_index == UINT32_MAX);
}

static void test_natural_and_packed_structs(void) {
    pl_layout_error_v1 error;
    pl_layout_field_v1 natural_fields[2] = {
        field("tag", 0u, 4u, 4u),
        field("value", 8u, 8u, 8u)
    };
    pl_layout_type_v1 natural = type(PL_LAYOUT_STRUCT, 16u, 8u);
    natural.field_count = 2u;
    natural.fields = natural_fields;
    assert(validate(&natural, &error) == PL_LAYOUT_OK);

    pl_layout_field_v1 aligned_fields[1] = {
        field("value", 0u, 4u, 4u)
    };
    pl_layout_type_v1 over_aligned = type(PL_LAYOUT_STRUCT, 16u, 16u);
    over_aligned.field_count = 1u;
    over_aligned.fields = aligned_fields;
    assert(validate(&over_aligned, &error) == PL_LAYOUT_OK);

    pl_layout_field_v1 packed_fields[2] = {
        field("tag", 0u, 1u, 1u),
        field("value", 1u, 4u, 4u)
    };
    pl_layout_type_v1 packed = type(PL_LAYOUT_STRUCT, 5u, 1u);
    packed.flags = PL_LAYOUT_TYPE_PACKED;
    packed.field_count = 2u;
    packed.fields = packed_fields;
    assert(validate(&packed, &error) == PL_LAYOUT_OK);
}

static void test_union_and_bitfields(void) {
    pl_layout_error_v1 error;
    pl_layout_field_v1 union_fields[2] = {
        field("wide", 0u, 8u, 8u),
        field("narrow", 0u, 4u, 4u)
    };
    pl_layout_type_v1 union_type = type(PL_LAYOUT_UNION, 8u, 8u);
    union_type.field_count = 2u;
    union_type.fields = union_fields;
    assert(validate(&union_type, &error) == PL_LAYOUT_OK);

    pl_layout_field_v1 bits[3] = {
        field("low", 0u, 4u, 4u),
        field("high", 0u, 4u, 4u),
        field("tail", 4u, 4u, 4u)
    };
    bits[0].flags = PL_LAYOUT_FIELD_BITFIELD;
    bits[0].bit_offset = 0u;
    bits[0].bit_width = 3u;
    bits[0].storage_bits = 32u;
    bits[1].flags = PL_LAYOUT_FIELD_BITFIELD;
    bits[1].bit_offset = 3u;
    bits[1].bit_width = 5u;
    bits[1].storage_bits = 32u;
    pl_layout_type_v1 bitfield_type = type(PL_LAYOUT_STRUCT, 8u, 4u);
    bitfield_type.field_count = 3u;
    bitfield_type.fields = bits;
    assert(validate(&bitfield_type, &error) == PL_LAYOUT_OK);

    bits[1].bit_offset = 2u;
    assert(validate(&bitfield_type, &error) == PL_LAYOUT_OVERLAP);
    assert(error.field_index == 1u);
}

static void test_negative_layout_cases(void) {
    pl_layout_error_v1 error;
    pl_layout_field_v1 overlap[2] = {
        field("left", 0u, 4u, 4u),
        field("right", 2u, 2u, 2u)
    };
    pl_layout_type_v1 invalid = type(PL_LAYOUT_STRUCT, 4u, 4u);
    invalid.field_count = 2u;
    invalid.fields = overlap;
    assert(validate(&invalid, &error) == PL_LAYOUT_OVERLAP);

    pl_layout_field_v1 misaligned[1] = { field("word", 2u, 4u, 4u) };
    invalid = type(PL_LAYOUT_STRUCT, 8u, 4u);
    invalid.field_count = 1u;
    invalid.fields = misaligned;
    assert(validate(&invalid, &error) == PL_LAYOUT_MISALIGNED);

    pl_layout_field_v1 outside[1] = { field("outside", 8u, 4u, 4u) };
    invalid = type(PL_LAYOUT_STRUCT, 8u, 4u);
    invalid.field_count = 1u;
    invalid.fields = outside;
    assert(validate(&invalid, &error) == PL_LAYOUT_OUT_OF_BOUNDS);

    pl_layout_field_v1 bad_bits[1] = { field("bad", 0u, 4u, 4u) };
    bad_bits[0].flags = PL_LAYOUT_FIELD_BITFIELD;
    bad_bits[0].bit_offset = 30u;
    bad_bits[0].bit_width = 8u;
    bad_bits[0].storage_bits = 32u;
    invalid = type(PL_LAYOUT_STRUCT, 4u, 4u);
    invalid.field_count = 1u;
    invalid.fields = bad_bits;
    assert(validate(&invalid, &error) == PL_LAYOUT_INVALID_BITFIELD);

    invalid.alignment = 3u;
    assert(validate(&invalid, &error) == PL_LAYOUT_INVALID_TYPE);
    assert(strcmp(pl_layout_status_string(PL_LAYOUT_OVERFLOW),
                  "PYT-LAYOUT-0008") == 0);
}

static void test_abi_and_arguments(void) {
    pl_layout_error_v1 error;
    pl_layout_type_v1 scalar = type(PL_LAYOUT_SCALAR, 4u, 4u);
    assert(pl_layout_contract_validate(NULL, NULL) == PL_LAYOUT_INVALID_ARGUMENT);
    pl_layout_error_init(&error);
    error.abi_version++;
    assert(pl_layout_contract_validate(&scalar, &error) == PL_LAYOUT_INVALID_ARGUMENT);

    pl_layout_error_init(&error);
    scalar.abi_version++;
    assert(pl_layout_contract_validate(&scalar, &error) == PL_LAYOUT_UNSUPPORTED_ABI);
}

int main(void) {
    test_scalar_and_array();
    test_natural_and_packed_structs();
    test_union_and_bitfields();
    test_negative_layout_cases();
    test_abi_and_arguments();
    puts("Pytyliki KREMNIY layout contract v1 tests passed");
    return 0;
}
