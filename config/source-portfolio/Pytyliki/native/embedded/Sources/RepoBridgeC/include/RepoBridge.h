#ifndef PTY_EMBEDDED_BRIDGE_H
#define PTY_EMBEDDED_BRIDGE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int pty_embedded_range_valid(uint64_t capacity, uint64_t offset, uint64_t length);
ptrdiff_t pty_embedded_find_byte(const uint8_t *bytes, size_t length, uint8_t value);
#ifdef __cplusplus
}
#endif
#endif
