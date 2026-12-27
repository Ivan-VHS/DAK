#include "RepoBridge.h"
#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#if defined(PTY_USE_X86_64_ASM) && defined(__x86_64__)
extern ptrdiff_t pty_embedded_find_byte_x86_64(const uint8_t *, size_t, int);
#endif

int pty_embedded_range_valid(uint64_t capacity, uint64_t offset, uint64_t length)
{
    return offset <= capacity && length <= capacity - offset;
}

ptrdiff_t pty_embedded_find_byte(const uint8_t *bytes, size_t length, uint8_t value)
{
#if !defined(PTY_USE_X86_64_ASM) || !defined(__x86_64__)
    size_t index;
#endif
    if (bytes == NULL || length == 0 || length > (size_t)PTRDIFF_MAX) return -1;
#if defined(PTY_USE_X86_64_ASM) && defined(__x86_64__)
    return pty_embedded_find_byte_x86_64(bytes, length, (int)value);
#else
    for (index = 0; index < length; ++index) {
        if (bytes[index] == value) return (ptrdiff_t)index;
    }
    return -1;
#endif
}

#ifdef REPO_BRIDGE_TEST_MAIN
#include <assert.h>
int main(void)
{
    static const uint8_t bytes[] = { 4, 8, 15, 16, 23, 42 };
    assert(pty_embedded_range_valid(64, 8, 16));
    assert(pty_embedded_range_valid(UINT64_MAX, UINT64_MAX, 0));
    assert(!pty_embedded_range_valid(64, 63, 2));
    assert(pty_embedded_find_byte(bytes, sizeof bytes, 23) == 4);
    assert(pty_embedded_find_byte(bytes, sizeof bytes, 7) == -1);
    assert(pty_embedded_find_byte(NULL, 1, 0) == -1);
    return 0;
}
#endif
