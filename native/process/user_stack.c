#include "dak/process/user_stack.h"
#include "dak/process/elf64_loader.h"

#include <stdbool.h>
#include <string.h>

#define POINTER_BYTES ((size_t)sizeof(uint64_t))
#define STACK_ALIGNMENT UINT64_C(16)

static bool bounded_string_length(
    const char *value,
    size_t *out_length
)
{
    size_t length = 0u;

    if (value == NULL || out_length == NULL) return false;
    while (length <= DAK_USER_STACK_MAX_STRING_BYTES && value[length] != '\0') {
        ++length;
    }
    if (length > DAK_USER_STACK_MAX_STRING_BYTES) return false;
    *out_length = length;
    return true;
}

static bool environment_key_valid(const char *value, size_t length)
{
    size_t index;

    for (index = 0u; index < length; ++index) {
        const unsigned char character = (unsigned char)value[index];
        if (character == (unsigned char)'=') return index > 0u;
        if (character < 0x20u || character == 0x7fu) return false;
    }
    return false;
}

static void write_u64(uint8_t *destination, uint64_t value)
{
    size_t index;
    for (index = 0u; index < sizeof(value); ++index) {
        destination[index] = (uint8_t)(value & UINT64_C(0xff));
        value >>= 8u;
    }
}

static dak_user_stack_status measure_strings(
    const char *const strings[],
    size_t count,
    size_t lengths[DAK_USER_STACK_MAX_ARGUMENTS],
    size_t *total_bytes,
    bool arguments
)
{
    size_t index;

    for (index = 0u; index < count; ++index) {
        size_t length;
        if (!bounded_string_length(strings[index], &length)) {
            return DAK_USER_STACK_INVALID_STRING;
        }
        if (arguments && index == 0u && length == 0u) {
            return DAK_USER_STACK_INVALID_STRING;
        }
        if (!arguments && !environment_key_valid(strings[index], length)) {
            return DAK_USER_STACK_INVALID_STRING;
        }
        if (length >= DAK_USER_STACK_MAX_STRING_BYTES) {
            return DAK_USER_STACK_LIMIT;
        }
        if (length + 1u > DAK_USER_STACK_MAX_STRINGS_BYTES - *total_bytes) {
            return DAK_USER_STACK_LIMIT;
        }
        lengths[index] = length + 1u;
        *total_bytes += length + 1u;
    }
    return DAK_USER_STACK_OK;
}

dak_user_stack_status dak_user_stack_build_v1(
    uint8_t *stack_memory,
    size_t stack_bytes,
    uint64_t stack_virtual_base,
    const char *const argv[],
    size_t argument_count,
    const char *const envp[],
    size_t environment_count,
    dak_user_stack_layout_v1 *out_layout
)
{
    size_t argument_lengths[DAK_USER_STACK_MAX_ARGUMENTS] = {0u};
    size_t environment_lengths[DAK_USER_STACK_MAX_ENVIRONMENT] = {0u};
    size_t argument_offsets[DAK_USER_STACK_MAX_ARGUMENTS] = {0u};
    size_t environment_offsets[DAK_USER_STACK_MAX_ENVIRONMENT] = {0u};
    size_t total_string_bytes = 0u;
    size_t cursor;
    size_t table_words;
    size_t table_bytes;
    size_t candidate;
    size_t stack_offset;
    uint64_t stack_end;
    uint64_t candidate_address;
    uint64_t aligned_address;
    uint8_t *table;
    dak_user_stack_layout_v1 layout;
    dak_user_stack_status status;
    size_t index;

    if (stack_memory == NULL || out_layout == NULL ||
        argv == NULL || argument_count == 0u ||
        (environment_count > 0u && envp == NULL)) {
        return DAK_USER_STACK_INVALID_ARGUMENT;
    }
    if (argument_count > DAK_USER_STACK_MAX_ARGUMENTS ||
        environment_count > DAK_USER_STACK_MAX_ENVIRONMENT ||
        stack_bytes == 0u ||
        (uint64_t)stack_bytes > DAK_USER_STACK_MAX_REGION_BYTES) {
        return DAK_USER_STACK_LIMIT;
    }
    if (stack_virtual_base < DAK_ELF64_USER_MIN ||
        stack_virtual_base >= DAK_ELF64_USER_MAX ||
        (uint64_t)stack_bytes > DAK_ELF64_USER_MAX - stack_virtual_base) {
        return DAK_USER_STACK_RANGE;
    }
    stack_end = stack_virtual_base + (uint64_t)stack_bytes;
    if (stack_end > DAK_ELF64_USER_MAX) return DAK_USER_STACK_RANGE;

    status = measure_strings(argv, argument_count, argument_lengths,
                             &total_string_bytes, true);
    if (status != DAK_USER_STACK_OK) return status;
    status = measure_strings(envp, environment_count, environment_lengths,
                             &total_string_bytes, false);
    if (status != DAK_USER_STACK_OK) return status;

    /* argc + argv[] + argv NULL + envp[] + envp NULL. */
    table_words = 1u + argument_count + 1u + environment_count + 1u;
    if (table_words > SIZE_MAX / POINTER_BYTES) return DAK_USER_STACK_LIMIT;
    table_bytes = table_words * POINTER_BYTES;
    if (total_string_bytes > stack_bytes) return DAK_USER_STACK_NO_SPACE;

    cursor = stack_bytes;
    for (index = environment_count; index > 0u; --index) {
        const size_t slot = index - 1u;
        if (environment_lengths[slot] > cursor) return DAK_USER_STACK_NO_SPACE;
        cursor -= environment_lengths[slot];
        environment_offsets[slot] = cursor;
    }
    for (index = argument_count; index > 0u; --index) {
        const size_t slot = index - 1u;
        if (argument_lengths[slot] > cursor) return DAK_USER_STACK_NO_SPACE;
        cursor -= argument_lengths[slot];
        argument_offsets[slot] = cursor;
    }

    if (table_bytes > cursor) return DAK_USER_STACK_NO_SPACE;
    candidate = cursor - table_bytes;
    candidate_address = stack_virtual_base + (uint64_t)candidate;
    aligned_address = candidate_address & ~(STACK_ALIGNMENT - 1u);
    if (aligned_address < stack_virtual_base) return DAK_USER_STACK_NO_SPACE;
    stack_offset = (size_t)(aligned_address - stack_virtual_base);
    if (stack_offset > candidate || table_bytes > cursor - stack_offset) {
        return DAK_USER_STACK_NO_SPACE;
    }

    /* No failure path remains after this point: commit the stack image. */
    memset(stack_memory + stack_offset, 0, stack_bytes - stack_offset);
    for (index = 0u; index < argument_count; ++index) {
        memcpy(stack_memory + argument_offsets[index], argv[index],
               argument_lengths[index]);
    }
    for (index = 0u; index < environment_count; ++index) {
        memcpy(stack_memory + environment_offsets[index], envp[index],
               environment_lengths[index]);
    }

    table = stack_memory + stack_offset;
    write_u64(table, (uint64_t)argument_count);
    layout.stack_pointer = stack_virtual_base + (uint64_t)stack_offset;
    layout.argv = layout.stack_pointer + POINTER_BYTES;
    layout.envp = layout.argv + (uint64_t)(argument_count + 1u) * POINTER_BYTES;
    layout.argument_count = (uint64_t)argument_count;
    layout.environment_count = (uint64_t)environment_count;
    layout.bytes_used = (uint64_t)(stack_bytes - stack_offset);

    for (index = 0u; index < argument_count; ++index) {
        const uint64_t pointer = stack_virtual_base + (uint64_t)argument_offsets[index];
        write_u64(table + POINTER_BYTES * (1u + index), pointer);
    }
    /* argv terminator is already zero from memset. */

    for (index = 0u; index < environment_count; ++index) {
        const size_t word_index = 1u + argument_count + 1u + index;
        const uint64_t pointer = stack_virtual_base + (uint64_t)environment_offsets[index];
        write_u64(table + POINTER_BYTES * word_index, pointer);
    }
    /* envp terminator is already zero from memset. */

    layout.struct_size = (uint32_t)sizeof(layout);
    layout.version = DAK_USER_STACK_ABI;
    *out_layout = layout;
    return DAK_USER_STACK_OK;
}

const char *dak_user_stack_status_name(dak_user_stack_status status)
{
    switch (status) {
    case DAK_USER_STACK_OK: return "ok";
    case DAK_USER_STACK_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_USER_STACK_INVALID_STRING: return "invalid-string";
    case DAK_USER_STACK_LIMIT: return "limit";
    case DAK_USER_STACK_RANGE: return "range";
    case DAK_USER_STACK_NO_SPACE: return "no-space";
    }
    return "unknown";
}
