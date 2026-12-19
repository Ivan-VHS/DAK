#include "runtime_memory.h"

#include <stdint.h>

/*
 * Volatile byte accesses keep freestanding primitives from being folded back
 * into calls to the very libc symbols they provide.
 */
void *dak_runtime_memcpy(void *destination, const void *source, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)destination;
    const volatile unsigned char *in =
        (const volatile unsigned char *)source;

    for (size_t index = 0u; index < count; ++index) {
        out[index] = in[index];
    }
    return destination;
}

void *dak_runtime_memmove(void *destination, const void *source, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)destination;
    const volatile unsigned char *in =
        (const volatile unsigned char *)source;
    const uintptr_t destination_address = (uintptr_t)destination;
    const uintptr_t source_address = (uintptr_t)source;

    if (count == 0u || destination == source) {
        return destination;
    }

    if (destination_address < source_address ||
        destination_address - source_address >= count) {
        for (size_t index = 0u; index < count; ++index) {
            out[index] = in[index];
        }
    } else {
        for (size_t index = count; index != 0u; --index) {
            out[index - 1u] = in[index - 1u];
        }
    }
    return destination;
}

void *dak_runtime_memset(void *destination, int value, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)destination;
    const unsigned char byte_value = (unsigned char)value;

    for (size_t index = 0u; index < count; ++index) {
        out[index] = byte_value;
    }
    return destination;
}

int dak_runtime_memcmp(const void *left, const void *right, size_t count)
{
    const volatile unsigned char *a = (const volatile unsigned char *)left;
    const volatile unsigned char *b = (const volatile unsigned char *)right;

    for (size_t index = 0u; index < count; ++index) {
        if (a[index] < b[index]) return -1;
        if (a[index] > b[index]) return 1;
    }
    return 0;
}

#ifndef DAK_RUNTIME_MEMORY_NO_LIBC_SHIMS
void *memcpy(void *destination, const void *source, size_t count)
{
    return dak_runtime_memcpy(destination, source, count);
}

void *memmove(void *destination, const void *source, size_t count)
{
    return dak_runtime_memmove(destination, source, count);
}

void *memset(void *destination, int value, size_t count)
{
    return dak_runtime_memset(destination, value, count);
}

int memcmp(const void *left, const void *right, size_t count)
{
    return dak_runtime_memcmp(left, right, count);
}
#endif
