#ifndef DAK_RUNTIME_MEMORY_H
#define DAK_RUNTIME_MEMORY_H

#include <stddef.h>

/* Freestanding-safe byte operations used by the native kernel runtime. */
void *dak_runtime_memcpy(void *destination, const void *source, size_t count);
void *dak_runtime_memmove(void *destination, const void *source, size_t count);
void *dak_runtime_memset(void *destination, int value, size_t count);
int dak_runtime_memcmp(const void *left, const void *right, size_t count);

#endif
