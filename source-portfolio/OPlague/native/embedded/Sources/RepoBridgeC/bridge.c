#include "RepoBridge.h"
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#if defined(OPL_USE_X86_64_ASM) && defined(__x86_64__)
extern ptrdiff_t opl_evidence_find_byte_x86_64(const uint8_t *, size_t, int);
#endif

ptrdiff_t opl_evidence_find_byte(const uint8_t *bytes, size_t length, uint8_t value)
{
#if !defined(OPL_USE_X86_64_ASM) || !defined(__x86_64__)
    size_t index;
#endif
    if (bytes == NULL || length == 0 || length > (size_t)PTRDIFF_MAX) return -1;
#if defined(OPL_USE_X86_64_ASM) && defined(__x86_64__)
    return opl_evidence_find_byte_x86_64(bytes, length, (int)value);
#else
    for (index = 0; index < length; ++index) {
        if (bytes[index] == value) return (ptrdiff_t)index;
    }
    return -1;
#endif
}

int opl_evidence_text_is_safe(const uint8_t *bytes, size_t length)
{
    size_t index;
    if (length > 4096 || (bytes == NULL && length != 0)) return 0;
    if (length == 0) return 1;
    if (opl_evidence_find_byte(bytes, length, 0) >= 0 || opl_evidence_find_byte(bytes, length, 0x1b) >= 0) return 0;
    for (index = 0; index < length; ++index) {
        uint8_t ch = bytes[index];
        if ((ch < 0x20 && ch != '\t' && ch != '\n' && ch != '\r') || ch == 0x7f) return 0;
    }
    return 1;
}

#ifdef REPO_BRIDGE_TEST_MAIN
#include <assert.h>
int main(void)
{
    static const uint8_t good[] = { 'P', 'C', 'I', '\t', 'V', 'E', 'N', '_', '1' };
    static const uint8_t bad_escape[] = { 'o', 'k', 0x1b, '[', '2', 'J' };
    static const uint8_t bad_nul[] = { 'a', 0, 'b' };
    assert(opl_evidence_text_is_safe(good, sizeof good));
    assert(!opl_evidence_text_is_safe(bad_escape, sizeof bad_escape));
    assert(!opl_evidence_text_is_safe(bad_nul, sizeof bad_nul));
    assert(!opl_evidence_text_is_safe(good, 4097));
    assert(opl_evidence_text_is_safe(NULL, 0));
    return 0;
}
#endif
