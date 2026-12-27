#include "abi_layout.h"

static size_t bounded_name_length(const char *name) {
    size_t length = 0u;
    while (length < PL_ABI_FIELD_NAME_MAX && name[length] != '\0') ++length;
    return length;
}

static int names_equal(const char *left, const char *right) {
    while (*left != '\0' && *right != '\0') {
        if (*left != *right) return 0;
        ++left;
        ++right;
    }
    return *left == *right;
}

static void clear_layout(pl_abi_aggregate_layout *layout) {
    uint8_t *bytes = (uint8_t *)layout;
    size_t index;
    for (index = 0u; index < sizeof(*layout); ++index) bytes[index] = 0u;
}

static void copy_name(char *target, const char *source, size_t length) {
    size_t index;
    for (index = 0u; index <= length; ++index) target[index] = source[index];
}

static int is_power_of_two(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int valid_alignment(uint32_t alignment) {
    return is_power_of_two(alignment) && alignment <= PL_ABI_MAX_ALIGNMENT;
}

static uint32_t field_alignment(uint32_t alignment, uint32_t packing) {
    return packing != 0u && alignment > packing ? packing : alignment;
}

static int align_up(uint64_t value, uint32_t alignment, uint64_t *out_value) {
    uint64_t mask = (uint64_t)alignment - 1u;
    if (out_value == NULL || value > UINT64_MAX - mask) return 0;
    *out_value = (value + mask) & ~mask;
    return 1;
}

static pl_abi_layout_status validate_field(const pl_abi_field *field) {
    size_t length;
    if (field == NULL || field->name == NULL || field->name[0] == '\0' ||
        field->size == 0u || field->has_explicit_offset > 1u) {
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    }
    length = bounded_name_length(field->name);
    if (length >= PL_ABI_FIELD_NAME_MAX) return PL_ABI_LAYOUT_CAPACITY_EXCEEDED;
    if (!valid_alignment(field->alignment)) return PL_ABI_LAYOUT_INVALID_ALIGNMENT;
    if ((field->size % field->alignment) != 0u) return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    return PL_ABI_LAYOUT_OK;
}

static int duplicate_name(const pl_abi_field *fields, size_t before,
                          const char *name) {
    size_t index;
    for (index = 0u; index < before; ++index) {
        if (names_equal(fields[index].name, name)) return 1;
    }
    return 0;
}

static pl_abi_layout_status validate_aggregate_options(size_t field_count,
                                                        uint32_t packing,
                                                        uint32_t explicit_alignment) {
    if (field_count == 0u) return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    if (field_count > PL_ABI_LAYOUT_MAX_FIELDS) return PL_ABI_LAYOUT_CAPACITY_EXCEEDED;
    if (packing != 0u && !valid_alignment(packing))
        return PL_ABI_LAYOUT_INVALID_ALIGNMENT;
    if (explicit_alignment != 0u && !valid_alignment(explicit_alignment))
        return PL_ABI_LAYOUT_INVALID_ALIGNMENT;
    return PL_ABI_LAYOUT_OK;
}

const char *pl_abi_layout_status_code(pl_abi_layout_status status) {
    static const char *const codes[] = {
        "KREM-ABI-OK",
        "KREM-ABI-E001",
        "KREM-ABI-E002",
        "KREM-ABI-E003",
        "KREM-ABI-E004",
        "KREM-ABI-E005",
        "KREM-ABI-E006",
        "KREM-ABI-E007",
        "KREM-ABI-E008"
    };
    if ((unsigned)status >= sizeof(codes) / sizeof(codes[0]))
        return "KREM-ABI-E001";
    return codes[(unsigned)status];
}

pl_abi_layout_status pl_abi_scalar_layout(uint64_t size, uint32_t alignment,
                                          pl_abi_type_layout *out_layout) {
    if (out_layout == NULL || size == 0u)
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    if (!valid_alignment(alignment))
        return PL_ABI_LAYOUT_INVALID_ALIGNMENT;
    if ((size % alignment) != 0u)
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    out_layout->size = size;
    out_layout->alignment = alignment;
    return PL_ABI_LAYOUT_OK;
}

pl_abi_layout_status pl_abi_array_layout(uint64_t element_size,
                                         uint32_t element_alignment,
                                         uint64_t count,
                                         pl_abi_type_layout *out_layout) {
    if (out_layout == NULL || element_size == 0u || count == 0u)
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    if (!valid_alignment(element_alignment))
        return PL_ABI_LAYOUT_INVALID_ALIGNMENT;
    if ((element_size % element_alignment) != 0u)
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    if (element_size > UINT64_MAX / count)
        return PL_ABI_LAYOUT_OVERFLOW;
    out_layout->size = element_size * count;
    out_layout->alignment = element_alignment;
    return PL_ABI_LAYOUT_OK;
}

pl_abi_layout_status pl_abi_struct_layout(const pl_abi_field *fields,
                                          size_t field_count,
                                          uint32_t packing,
                                          uint32_t explicit_alignment,
                                          pl_abi_aggregate_layout *out_layout) {
    pl_abi_layout_status status;
    uint64_t cursor = 0u;
    uint32_t aggregate_alignment = 1u;
    size_t index;

    if (fields == NULL || out_layout == NULL)
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    status = validate_aggregate_options(field_count, packing, explicit_alignment);
    if (status != PL_ABI_LAYOUT_OK) return status;
    clear_layout(out_layout);

    for (index = 0u; index < field_count; ++index) {
        const pl_abi_field *field = &fields[index];
        pl_abi_field_layout *placed = &out_layout->fields[index];
        uint32_t alignment;
        uint64_t offset;
        uint64_t end;
        size_t name_length;

        status = validate_field(field);
        if (status != PL_ABI_LAYOUT_OK) return status;
        if (duplicate_name(fields, index, field->name))
            return PL_ABI_LAYOUT_DUPLICATE_FIELD;

        alignment = field_alignment(field->alignment, packing);
        if (alignment > aggregate_alignment) aggregate_alignment = alignment;

        if (field->has_explicit_offset != 0u) {
            offset = field->offset;
            if (offset < cursor) return PL_ABI_LAYOUT_OVERLAP;
        } else if (!align_up(cursor, alignment, &offset)) {
            return PL_ABI_LAYOUT_OVERFLOW;
        }
        if ((offset % alignment) != 0u)
            return PL_ABI_LAYOUT_MISALIGNED_OFFSET;
        if (field->size > UINT64_MAX - offset)
            return PL_ABI_LAYOUT_OVERFLOW;
        end = offset + field->size;

        name_length = bounded_name_length(field->name);
        copy_name(placed->name, field->name, name_length);
        placed->offset = offset;
        placed->size = field->size;
        placed->alignment = alignment;
        cursor = end;
    }

    if (explicit_alignment != 0u) {
        if (explicit_alignment < aggregate_alignment)
            return PL_ABI_LAYOUT_INVALID_ALIGNMENT;
        aggregate_alignment = explicit_alignment;
    }
    if (!align_up(cursor, aggregate_alignment, &out_layout->size))
        return PL_ABI_LAYOUT_OVERFLOW;
    out_layout->alignment = aggregate_alignment;
    out_layout->field_count = field_count;
    return PL_ABI_LAYOUT_OK;
}

pl_abi_layout_status pl_abi_union_layout(const pl_abi_field *fields,
                                         size_t field_count,
                                         uint32_t packing,
                                         uint32_t explicit_alignment,
                                         pl_abi_aggregate_layout *out_layout) {
    pl_abi_layout_status status;
    uint64_t largest_size = 0u;
    uint32_t aggregate_alignment = 1u;
    size_t index;

    if (fields == NULL || out_layout == NULL)
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    status = validate_aggregate_options(field_count, packing, explicit_alignment);
    if (status != PL_ABI_LAYOUT_OK) return status;
    clear_layout(out_layout);

    for (index = 0u; index < field_count; ++index) {
        const pl_abi_field *field = &fields[index];
        pl_abi_field_layout *placed = &out_layout->fields[index];
        uint32_t alignment;
        size_t name_length;

        status = validate_field(field);
        if (status != PL_ABI_LAYOUT_OK) return status;
        if (field->has_explicit_offset != 0u)
            return PL_ABI_LAYOUT_INVALID_ARGUMENT;
        if (duplicate_name(fields, index, field->name))
            return PL_ABI_LAYOUT_DUPLICATE_FIELD;

        alignment = field_alignment(field->alignment, packing);
        if (alignment > aggregate_alignment) aggregate_alignment = alignment;
        if (field->size > largest_size) largest_size = field->size;

        name_length = bounded_name_length(field->name);
        copy_name(placed->name, field->name, name_length);
        placed->offset = 0u;
        placed->size = field->size;
        placed->alignment = alignment;
    }

    if (explicit_alignment != 0u) {
        if (explicit_alignment < aggregate_alignment)
            return PL_ABI_LAYOUT_INVALID_ALIGNMENT;
        aggregate_alignment = explicit_alignment;
    }
    if (!align_up(largest_size, aggregate_alignment, &out_layout->size))
        return PL_ABI_LAYOUT_OVERFLOW;
    out_layout->alignment = aggregate_alignment;
    out_layout->field_count = field_count;
    return PL_ABI_LAYOUT_OK;
}

uint64_t pl_abi_sizeof(const pl_abi_type_layout *layout) {
    return layout == NULL ? 0u : layout->size;
}

uint32_t pl_abi_alignof(const pl_abi_type_layout *layout) {
    return layout == NULL ? 0u : layout->alignment;
}

pl_abi_layout_status pl_abi_offsetof(const pl_abi_aggregate_layout *layout,
                                     const char *field_name,
                                     uint64_t *out_offset) {
    size_t index;
    if (layout == NULL || field_name == NULL || field_name[0] == '\0' ||
        out_offset == NULL || layout->field_count > PL_ABI_LAYOUT_MAX_FIELDS)
        return PL_ABI_LAYOUT_INVALID_ARGUMENT;
    for (index = 0u; index < layout->field_count; ++index) {
        if (names_equal(layout->fields[index].name, field_name)) {
            *out_offset = layout->fields[index].offset;
            return PL_ABI_LAYOUT_OK;
        }
    }
    return PL_ABI_LAYOUT_NOT_FOUND;
}
