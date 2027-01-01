#ifndef DUCK_KERNEL_BRIDGE_H
#define DUCK_KERNEL_BRIDGE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int duck_memory_range_valid(uint64_t base, uint64_t length, uint64_t limit, uint64_t page_size);
int duck_boot_argument_valid(const char *argument, size_t capacity);
ptrdiff_t duck_kernel_find_byte(const unsigned char *bytes, size_t length, unsigned char value);
#ifdef __cplusplus
}
#endif
#endif
