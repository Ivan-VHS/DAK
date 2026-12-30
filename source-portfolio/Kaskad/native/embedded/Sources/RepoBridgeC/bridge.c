#include "RepoBridge.h"
#include <stddef.h>
#include <stdint.h>
#if defined(K3_USE_X86_64_ASM) && defined(__x86_64__)
extern int k3_group_sequence_valid_x86_64(const uint16_t *, size_t);
#endif

int k3_group_sequence_valid(const uint16_t *groups, size_t count)
{
#if !defined(K3_USE_X86_64_ASM) || !defined(__x86_64__)
    size_t index;
#endif
    if (groups == NULL || count == 0 || count > 4096) return 0;
#if defined(K3_USE_X86_64_ASM) && defined(__x86_64__)
    return k3_group_sequence_valid_x86_64(groups, count);
#else
    for (index = 0; index < count; ++index) {
        if (groups[index] > 999) return 0;
    }
    return 1;
#endif
}

#ifdef REPO_BRIDGE_TEST_MAIN
#include <assert.h>
int main(void)
{
    static const uint16_t valid[] = { 0, 7, 700, 999 };
    static const uint16_t invalid[] = { 7, 1000 };
    assert(k3_group_sequence_valid(valid, sizeof valid / sizeof valid[0]));
    assert(!k3_group_sequence_valid(invalid, sizeof invalid / sizeof invalid[0]));
    assert(!k3_group_sequence_valid(valid, 0));
    assert(!k3_group_sequence_valid(NULL, 1));
    return 0;
}
#endif
