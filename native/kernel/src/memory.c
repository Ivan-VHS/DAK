#include <stddef.h>
#include <stdint.h>

/*
 * Freestanding memory primitives for the early kernel image.
 *
 * Volatile byte accesses prevent the optimizer from lowering these loops
 * back into unresolved hosted-library calls in a -nostdlib build.
 */
void *memcpy(void *destination, const void *source, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)destination;
    const volatile unsigned char *in = (const volatile unsigned char *)source;

    for (size_t index = 0U; index < count; ++index) {
        out[index] = in[index];
    }
    return destination;
}

void *memmove(void *destination, const void *source, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)destination;
    const volatile unsigned char *in = (const volatile unsigned char *)source;
    const uintptr_t out_address = (uintptr_t)destination;
    const uintptr_t in_address = (uintptr_t)source;

    if (out_address > in_address && out_address - in_address < count) {
        for (size_t index = count; index > 0U; --index) {
            out[index - 1U] = in[index - 1U];
        }
    } else {
        for (size_t index = 0U; index < count; ++index) {
            out[index] = in[index];
        }
    }
    return destination;
}

void *memset(void *destination, int value, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)destination;
    const unsigned char byte = (unsigned char)value;

    for (size_t index = 0U; index < count; ++index) {
        out[index] = byte;
    }
    return destination;
}

/* GCC/Clang fortified entry points used by some hosted compilation defaults. */
void *__memmove_chk(void *destination, const void *source,
                    size_t count, size_t destination_size)
{
    if (count > destination_size) __builtin_trap();
    return memmove(destination, source, count);
}

void *__memcpy_chk(void *destination, const void *source,
                   size_t count, size_t destination_size)
{
    if (count > destination_size) __builtin_trap();
    return memcpy(destination, source, count);
}

void *__memset_chk(void *destination, int value,
                   size_t count, size_t destination_size)
{
    if (count > destination_size) __builtin_trap();
    return memset(destination, value, count);
}
