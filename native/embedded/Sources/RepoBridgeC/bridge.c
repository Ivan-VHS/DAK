#include "RepoBridge.h"
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#if defined(DUCK_USE_X86_64_ASM) && defined(__x86_64__)
extern ptrdiff_t duck_kernel_find_byte_x86_64(const unsigned char *, size_t, int);
#endif

ptrdiff_t duck_kernel_find_byte(const unsigned char *bytes, size_t length, unsigned char value)
{
#if !defined(DUCK_USE_X86_64_ASM) || !defined(__x86_64__)
    size_t index;
#endif
    if (bytes == NULL || length == 0 || length > (size_t)PTRDIFF_MAX) return -1;
#if defined(DUCK_USE_X86_64_ASM) && defined(__x86_64__)
    return duck_kernel_find_byte_x86_64(bytes, length, (int)value);
#else
    for (index = 0; index < length; ++index) {
        if (bytes[index] == value) return (ptrdiff_t)index;
    }
    return -1;
#endif
}

int duck_memory_range_valid(uint64_t base, uint64_t length, uint64_t limit, uint64_t page_size)
{
    if (length == 0 || page_size == 0 || (page_size & (page_size - 1)) != 0) return 0;
    if ((base & (page_size - 1)) != 0 || (length & (page_size - 1)) != 0) return 0;
    if (base > limit || length > limit - base) return 0;
    return 1;
}

int duck_boot_argument_valid(const char *argument, size_t capacity)
{
    ptrdiff_t end;
    size_t index;
    if (argument == NULL || capacity < 2 || capacity > 257) return 0;
    end = duck_kernel_find_byte((const unsigned char *)argument, capacity, 0);
    if (end < 1 || end > 255) return 0;
    for (index = 0; index < (size_t)end; ++index) {
        unsigned char ch = (unsigned char)argument[index];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.' || ch == '=' || ch == ',')) return 0;
    }
    return 1;
}

#ifdef REPO_BRIDGE_TEST_MAIN
#include <assert.h>
int main(void)
{
    assert(duck_memory_range_valid(0x2000, 0x1000, 0x10000, 0x1000));
    assert(!duck_memory_range_valid(UINT64_MAX - 0x7ff, 0x1000, UINT64_MAX, 0x1000));
    assert(!duck_memory_range_valid(0x2001, 0x1000, 0x10000, 0x1000));
    assert(!duck_memory_range_valid(0x2000, 0, 0x10000, 0x1000));
    assert(duck_boot_argument_valid("root=UUID-abc,quiet", 20));
    assert(!duck_boot_argument_valid("root=/tmp", 10));
    return 0;
}
#endif
