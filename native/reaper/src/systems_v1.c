#include "dak/reaper/systems_v1.h"

#include <stdlib.h>
#include <string.h>

#define DAK_REAPER_KNOWN_TYPE_FLAGS \
    ((uint32_t)(DAK_REAPER_TYPE_F_PACKED | DAK_REAPER_TYPE_F_OPAQUE))
#define DAK_REAPER_KNOWN_FIELD_FLAGS \
    ((uint32_t)(DAK_REAPER_FIELD_F_UNALIGNED | DAK_REAPER_FIELD_F_MUTABLE | \
                DAK_REAPER_FIELD_F_ATOMIC))
#define DAK_REAPER_KNOWN_MEMORY_PERMISSIONS \
    ((uint32_t)(DAK_REAPER_MEMORY_READ | DAK_REAPER_MEMORY_WRITE | \
                DAK_REAPER_MEMORY_EXEC))

typedef struct TypeWalkFrame {
    size_t type_index;
    uint32_t next_field;
} TypeWalkFrame;

static int is_power_of_two_u32(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static const DakReaperTypeV1 *find_type(
    const DakReaperTypeV1 *types,
    size_t count,
    uint32_t type_id,
    size_t *index_out
) {
    for (size_t i = 0U; i < count; ++i) {
        if (types[i].type_id == type_id) {
            if (index_out != NULL) *index_out = i;
            return &types[i];
        }
    }
    return NULL;
}

static uint64_t primitive_size(uint32_t kind) {
    switch (kind) {
    case DAK_REAPER_TYPE_UNIT: return 0U;
    case DAK_REAPER_TYPE_BOOL:
    case DAK_REAPER_TYPE_I8:
    case DAK_REAPER_TYPE_U8: return 1U;
    case DAK_REAPER_TYPE_I16:
    case DAK_REAPER_TYPE_U16: return 2U;
    case DAK_REAPER_TYPE_I32:
    case DAK_REAPER_TYPE_U32: return 4U;
    case DAK_REAPER_TYPE_I64:
    case DAK_REAPER_TYPE_U64:
    case DAK_REAPER_TYPE_ISIZE:
    case DAK_REAPER_TYPE_USIZE:
    case DAK_REAPER_TYPE_HANDLE: return 8U;
    default: return UINT64_MAX;
    }
}

static int valid_primitive_alignment(uint32_t kind, uint32_t alignment) {
    uint64_t size = primitive_size(kind);
    if (size == UINT64_MAX) return 0;
    if (size == 0U) return alignment == 1U;
    return alignment == size;
}

static DakReaperSystemsStatusV1 validate_type_shape(
    const DakReaperTypeV1 *type
) {
    if (type == NULL || type->type_id == 0U || type->name == NULL ||
        type->name[0] == '\0' || type->kind < DAK_REAPER_TYPE_UNIT ||
        type->kind > DAK_REAPER_TYPE_HANDLE ||
        !is_power_of_two_u32(type->alignment) ||
        type->alignment > DAK_REAPER_MAX_ALIGNMENT ||
        (type->flags & ~DAK_REAPER_KNOWN_TYPE_FLAGS) != 0U) {
        return DAK_REAPER_SYSTEMS_INVALID_TYPE;
    }
    if (type->size != 0U && type->size % type->alignment != 0U) {
        return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
    }

    if (primitive_size(type->kind) != UINT64_MAX) {
        uint64_t expected_size = primitive_size(type->kind);
        if (type->size != expected_size ||
            !valid_primitive_alignment(type->kind, type->alignment) ||
            type->flags != 0U || type->field_count != 0U || type->fields != NULL ||
            type->element_type_id != 0U || type->element_count != 0U ||
            type->enum_count != 0U || type->enum_values != NULL) {
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        }
        return DAK_REAPER_SYSTEMS_OK;
    }

    if (type->kind == DAK_REAPER_TYPE_POINTER) {
        if (type->size != 8U || type->alignment != 8U || type->flags != 0U ||
            type->element_type_id == 0U || type->element_count != 0U ||
            type->field_count != 0U || type->fields != NULL ||
            type->enum_count != 0U || type->enum_values != NULL)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        return DAK_REAPER_SYSTEMS_OK;
    }
    if (type->kind == DAK_REAPER_TYPE_SLICE) {
        if (type->size != 16U || type->alignment != 8U || type->flags != 0U ||
            type->element_type_id == 0U || type->element_count != 0U ||
            type->field_count != 0U || type->fields != NULL ||
            type->enum_count != 0U || type->enum_values != NULL)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        return DAK_REAPER_SYSTEMS_OK;
    }
    if (type->kind == DAK_REAPER_TYPE_ARRAY) {
        if (type->flags != 0U || type->element_type_id == 0U ||
            type->element_count == 0U ||
            type->field_count != 0U || type->fields != NULL ||
            type->enum_count != 0U || type->enum_values != NULL)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        return DAK_REAPER_SYSTEMS_OK;
    }
    if (type->kind == DAK_REAPER_TYPE_STRUCT) {
        if ((type->flags & DAK_REAPER_TYPE_F_OPAQUE) != 0U) {
            return type->field_count == 0U && type->fields == NULL
                ? DAK_REAPER_SYSTEMS_OK : DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        }
        if (type->field_count > DAK_REAPER_MAX_FIELDS ||
            (type->field_count != 0U && type->fields == NULL) ||
            type->element_type_id != 0U || type->element_count != 0U ||
            type->enum_count != 0U || type->enum_values != NULL)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        if ((type->flags & DAK_REAPER_TYPE_F_PACKED) != 0U &&
            type->alignment != 1U)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        return DAK_REAPER_SYSTEMS_OK;
    }
    if (type->kind == DAK_REAPER_TYPE_ENUM) {
        if (type->flags != 0U ||
            (type->size != 1U && type->size != 2U &&
             type->size != 4U && type->size != 8U) ||
            type->alignment != type->size || type->enum_count == 0U ||
            type->enum_values == NULL || type->field_count != 0U ||
            type->fields != NULL || type->element_type_id != 0U ||
            type->element_count != 0U)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        for (uint32_t i = 0U; i < type->enum_count; ++i) {
            for (uint32_t j = i + 1U; j < type->enum_count; ++j) {
                if (type->enum_values[i] == type->enum_values[j])
                    return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
            }
        }
        return DAK_REAPER_SYSTEMS_OK;
    }
    return DAK_REAPER_SYSTEMS_INVALID_TYPE;
}

static DakReaperSystemsStatusV1 validate_struct_fields(
    const DakReaperTypeV1 *types,
    size_t type_count,
    const DakReaperTypeV1 *type
) {
    uint64_t max_field_alignment = 1U;
    for (uint32_t i = 0U; i < type->field_count; ++i) {
        const DakReaperFieldV1 *field = &type->fields[i];
        const DakReaperTypeV1 *field_type;
        uint64_t field_end;
        if (field->name == NULL || field->name[0] == '\0' ||
            field->type_id == 0U || field->size == 0U ||
            !is_power_of_two_u32(field->alignment) ||
            field->alignment > DAK_REAPER_MAX_ALIGNMENT ||
            field->reserved != 0U ||
            (field->flags & ~DAK_REAPER_KNOWN_FIELD_FLAGS) != 0U ||
            field->offset > UINT64_MAX - field->size) {
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        }
        field_end = field->offset + field->size;
        if (field_end > type->size) return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        if ((field->flags & DAK_REAPER_FIELD_F_UNALIGNED) == 0U &&
            field->offset % field->alignment != 0U)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        if (field->alignment > max_field_alignment)
            max_field_alignment = field->alignment;
        field_type = find_type(types, type_count, field->type_id, NULL);
        if (field_type == NULL) return DAK_REAPER_SYSTEMS_UNKNOWN_TYPE;
        if (field_type->size != field->size ||
            field_type->alignment != field->alignment)
            return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        for (uint32_t j = i + 1U; j < type->field_count; ++j) {
            const DakReaperFieldV1 *other = &type->fields[j];
            uint64_t other_end;
            if (other->name != NULL && strcmp(field->name, other->name) == 0)
                return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
            if (other->offset > UINT64_MAX - other->size)
                return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
            other_end = other->offset + other->size;
            if (field->offset < other_end && other->offset < field_end)
                return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
        }
    }
    if ((type->flags & DAK_REAPER_TYPE_F_PACKED) == 0U &&
        type->alignment < max_field_alignment)
        return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
    return DAK_REAPER_SYSTEMS_OK;
}

static DakReaperSystemsStatusV1 validate_no_value_cycles(
    const DakReaperTypeV1 *types,
    size_t type_count
) {
    uint8_t *state = (uint8_t *)calloc(type_count, sizeof *state);
    TypeWalkFrame *stack = (TypeWalkFrame *)calloc(type_count, sizeof *stack);
    if (state == NULL || stack == NULL) {
        free(state);
        free(stack);
        return DAK_REAPER_SYSTEMS_INVALID_ARGUMENT;
    }

    for (size_t root = 0U; root < type_count; ++root) {
        size_t depth = 0U;
        if (state[root] != 0U || types[root].kind != DAK_REAPER_TYPE_STRUCT ||
            (types[root].flags & DAK_REAPER_TYPE_F_OPAQUE) != 0U)
            continue;
        state[root] = 1U;
        stack[depth++] = (TypeWalkFrame){root, 0U};
        while (depth != 0U) {
            TypeWalkFrame *frame = &stack[depth - 1U];
            const DakReaperTypeV1 *type = &types[frame->type_index];
            int pushed = 0;
            while (frame->next_field < type->field_count) {
                const DakReaperFieldV1 *field =
                    &type->fields[frame->next_field++];
                size_t target_index = 0U;
                const DakReaperTypeV1 *target = find_type(
                    types, type_count, field->type_id, &target_index);
                if (target == NULL) continue; /* reported by field validation */
                if (target->kind == DAK_REAPER_TYPE_POINTER ||
                    target->kind == DAK_REAPER_TYPE_SLICE ||
                    target->kind == DAK_REAPER_TYPE_HANDLE)
                    continue;
                if (target->kind == DAK_REAPER_TYPE_ARRAY) {
                    target = find_type(types, type_count,
                                       target->element_type_id, &target_index);
                    if (target == NULL || target->kind == DAK_REAPER_TYPE_POINTER ||
                        target->kind == DAK_REAPER_TYPE_SLICE ||
                        target->kind == DAK_REAPER_TYPE_HANDLE)
                        continue;
                }
                if (target->kind != DAK_REAPER_TYPE_STRUCT ||
                    (target->flags & DAK_REAPER_TYPE_F_OPAQUE) != 0U)
                    continue;
                if (state[target_index] == 1U) {
                    free(state);
                    free(stack);
                    return DAK_REAPER_SYSTEMS_RECURSIVE_VALUE_TYPE;
                }
                if (state[target_index] == 0U) {
                    if (depth >= type_count) {
                        free(state);
                        free(stack);
                        return DAK_REAPER_SYSTEMS_RECURSIVE_VALUE_TYPE;
                    }
                    state[target_index] = 1U;
                    stack[depth++] = (TypeWalkFrame){target_index, 0U};
                    pushed = 1;
                    break;
                }
            }
            if (!pushed && frame->next_field >= type->field_count) {
                state[frame->type_index] = 2U;
                --depth;
            }
        }
    }
    free(state);
    free(stack);
    return DAK_REAPER_SYSTEMS_OK;
}

DakReaperSystemsStatusV1 dak_reaper_types_validate_v1(
    const DakReaperTypeV1 *types,
    size_t type_count
) {
    if (types == NULL || type_count == 0U ||
        type_count > DAK_REAPER_MAX_TYPES)
        return DAK_REAPER_SYSTEMS_INVALID_ARGUMENT;

    for (size_t i = 0U; i < type_count; ++i) {
        DakReaperSystemsStatusV1 status = validate_type_shape(&types[i]);
        if (status != DAK_REAPER_SYSTEMS_OK) return status;
        if (find_type(types, i, types[i].type_id, NULL) != NULL)
            return DAK_REAPER_SYSTEMS_DUPLICATE_ID;
        for (size_t prior = 0U; prior < i; ++prior) {
            if (strcmp(types[prior].name, types[i].name) == 0)
                return DAK_REAPER_SYSTEMS_DUPLICATE_ID;
        }
    }

    for (size_t i = 0U; i < type_count; ++i) {
        const DakReaperTypeV1 *type = &types[i];
        if (type->kind == DAK_REAPER_TYPE_POINTER ||
            type->kind == DAK_REAPER_TYPE_SLICE ||
            type->kind == DAK_REAPER_TYPE_ARRAY) {
            const DakReaperTypeV1 *element = find_type(
                types, type_count, type->element_type_id, NULL);
            if (element == NULL) return DAK_REAPER_SYSTEMS_UNKNOWN_TYPE;
            if (type->kind == DAK_REAPER_TYPE_ARRAY) {
                if (element->size != 0U &&
                    (uint64_t)type->element_count > UINT64_MAX / element->size)
                    return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
                if ((uint64_t)type->element_count * element->size != type->size ||
                    element->alignment != type->alignment)
                    return DAK_REAPER_SYSTEMS_INVALID_LAYOUT;
            }
        }
        if (type->kind == DAK_REAPER_TYPE_STRUCT &&
            (type->flags & DAK_REAPER_TYPE_F_OPAQUE) == 0U) {
            DakReaperSystemsStatusV1 status =
                validate_struct_fields(types, type_count, type);
            if (status != DAK_REAPER_SYSTEMS_OK) return status;
        }
    }
    return validate_no_value_cycles(types, type_count);
}

static int valid_memory_permissions(uint32_t permissions) {
    if ((permissions & ~DAK_REAPER_KNOWN_MEMORY_PERMISSIONS) != 0U)
        return 0;
    return (permissions & (DAK_REAPER_MEMORY_WRITE | DAK_REAPER_MEMORY_EXEC)) !=
        (DAK_REAPER_MEMORY_WRITE | DAK_REAPER_MEMORY_EXEC);
}

DakReaperSystemsStatusV1 dak_reaper_memory_region_validate_v1(
    const DakReaperMemoryRegionV1 *region
) {
    if (region == NULL || region->base == 0U || region->length == 0U ||
        !is_power_of_two_u32(region->alignment) ||
        region->alignment > DAK_REAPER_MAX_ALIGNMENT ||
        region->base % region->alignment != 0U ||
        region->length > UINT64_MAX - region->base ||
        !valid_memory_permissions(region->permissions) ||
        region->reserved != 0U ||
        region->address_space < DAK_REAPER_ADDRESS_KERNEL ||
        region->address_space > DAK_REAPER_ADDRESS_PHYSICAL ||
        region->memory_kind < DAK_REAPER_MEMORY_HEAP ||
        region->memory_kind > DAK_REAPER_MEMORY_MMIO ||
        region->ownership < DAK_REAPER_OWNERSHIP_BORROWED ||
        region->ownership > DAK_REAPER_OWNERSHIP_PINNED)
        return DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION;
    if ((region->ownership == DAK_REAPER_OWNERSHIP_OWNED ||
         region->ownership == DAK_REAPER_OWNERSHIP_PINNED) &&
        region->generation == 0U)
        return DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION;
    if (region->memory_kind == DAK_REAPER_MEMORY_MMIO &&
        (region->address_space != DAK_REAPER_ADDRESS_DEVICE ||
         (region->permissions & DAK_REAPER_MEMORY_EXEC) != 0U))
        return DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION;
    if (region->memory_kind == DAK_REAPER_MEMORY_DMA &&
        (region->address_space != DAK_REAPER_ADDRESS_PHYSICAL ||
         region->ownership != DAK_REAPER_OWNERSHIP_PINNED))
        return DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION;
    return DAK_REAPER_SYSTEMS_OK;
}

DakReaperSystemsStatusV1 dak_reaper_memory_access_validate_v1(
    const DakReaperMemoryRegionV1 *region,
    uint64_t offset,
    uint64_t length,
    uint32_t required_permissions
) {
    DakReaperSystemsStatusV1 status =
        dak_reaper_memory_region_validate_v1(region);
    if (status != DAK_REAPER_SYSTEMS_OK) return status;
    if (length > region->length || offset > region->length - length)
        return DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION;
    if ((required_permissions & ~DAK_REAPER_KNOWN_MEMORY_PERMISSIONS) != 0U ||
        (required_permissions & region->permissions) != required_permissions)
        return DAK_REAPER_SYSTEMS_MEMORY_ACCESS_DENIED;
    return DAK_REAPER_SYSTEMS_OK;
}

static int user_range_valid(uint64_t base, uint64_t length) {
    if (length == 0U) return base == 0U || base < DAK_REAPER_USER_LIMIT;
    return base != 0U && base < DAK_REAPER_USER_LIMIT &&
        length <= DAK_REAPER_USER_LIMIT - base;
}

DakReaperSystemsStatusV1 dak_reaper_syscall_validate_v1(
    const DakReaperSyscallRequestV1 *request
) {
    if (request == NULL) return DAK_REAPER_SYSTEMS_INVALID_ARGUMENT;
    if (request->abi_version != DAK_REAPER_SYSTEMS_ABI_V1)
        return DAK_REAPER_SYSTEMS_UNSUPPORTED_ABI;
    if (request->flags != 0U || request->argument_count > 6U)
        return DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
    for (uint32_t i = request->argument_count; i < 6U; ++i) {
        if (request->arguments[i] != 0U)
            return DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
    }

    switch (request->syscall_number) {
    case DAK_REAPER_SYSCALL_WRITE:
    case DAK_REAPER_SYSCALL_READ:
        if (request->argument_count != 3U || request->arguments[0] > INT64_MAX)
            return DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
        if (request->arguments[2] > DAK_REAPER_MAX_TRANSFER)
            return DAK_REAPER_SYSTEMS_SYSCALL_LIMIT;
        if (!user_range_valid(request->arguments[1], request->arguments[2]))
            return DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
        return DAK_REAPER_SYSTEMS_OK;
    case DAK_REAPER_SYSCALL_OPEN:
        if (request->argument_count != 3U || request->arguments[1] == 0U)
            return DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
        if (request->arguments[1] > DAK_REAPER_MAX_PATH)
            return DAK_REAPER_SYSTEMS_SYSCALL_LIMIT;
        if (!user_range_valid(request->arguments[0], request->arguments[1]) ||
            request->arguments[2] > UINT32_MAX)
            return DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
        return DAK_REAPER_SYSTEMS_OK;
    case DAK_REAPER_SYSCALL_CLOSE:
        if (request->argument_count != 1U || request->arguments[0] > INT64_MAX)
            return DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
        return DAK_REAPER_SYSTEMS_OK;
    case DAK_REAPER_SYSCALL_YIELD:
        return request->argument_count == 0U
            ? DAK_REAPER_SYSTEMS_OK
            : DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS;
    default:
        return DAK_REAPER_SYSTEMS_UNKNOWN_SYSCALL;
    }
}

const char *dak_reaper_systems_status_name_v1(DakReaperSystemsStatusV1 status) {
    switch (status) {
    case DAK_REAPER_SYSTEMS_OK: return "ok";
    case DAK_REAPER_SYSTEMS_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_REAPER_SYSTEMS_UNSUPPORTED_ABI: return "unsupported-abi";
    case DAK_REAPER_SYSTEMS_INVALID_TYPE: return "invalid-type";
    case DAK_REAPER_SYSTEMS_DUPLICATE_ID: return "duplicate-type-id";
    case DAK_REAPER_SYSTEMS_UNKNOWN_TYPE: return "unknown-type";
    case DAK_REAPER_SYSTEMS_INVALID_LAYOUT: return "invalid-layout";
    case DAK_REAPER_SYSTEMS_RECURSIVE_VALUE_TYPE: return "recursive-value-type";
    case DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION: return "invalid-memory-region";
    case DAK_REAPER_SYSTEMS_MEMORY_ACCESS_DENIED: return "memory-access-denied";
    case DAK_REAPER_SYSTEMS_UNKNOWN_SYSCALL: return "unknown-syscall";
    case DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS: return "invalid-syscall-arguments";
    case DAK_REAPER_SYSTEMS_SYSCALL_LIMIT: return "syscall-limit";
    }
    return "unknown-status";
}
