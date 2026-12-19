#include <stddef.h>

/*
 * Freestanding byte primitives for the early kernel image.
 *
 * Volatile byte accesses prevent the compiler from recognizing these loops
 * and lowering them back into unresolved libc calls while building with
 * -nostdlib.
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

void *memset(void *destination, int value, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)destination;
    const unsigned char byte = (unsigned char)value;

    for (size_t index = 0U; index < count; ++index) {
        out[index] = byte;
    }

    return destination;
}
