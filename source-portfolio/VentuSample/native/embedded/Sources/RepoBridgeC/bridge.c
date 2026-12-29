#include "RepoBridge.h"
#include <stdint.h>
#include <stddef.h>
#if defined(VENTU_USE_X86_64_ASM) && defined(__x86_64__)
extern int32_t ventu_gain_q15_x86_64(int16_t sample, int32_t gain_q15);
#endif

int ventu_gain_q15(int16_t sample, int32_t gain_q15, int16_t *output)
{
#if !defined(VENTU_USE_X86_64_ASM) || !defined(__x86_64__)
    int64_t product;
#endif
    int64_t scaled;
    if (output == NULL || gain_q15 < 0 || gain_q15 > 131072) return -1;
#if defined(VENTU_USE_X86_64_ASM) && defined(__x86_64__)
    scaled = (int64_t)ventu_gain_q15_x86_64(sample, gain_q15);
#else
    product = (int64_t)sample * (int64_t)gain_q15;
    scaled = (product >= 0 ? product + 16384 : product - 16384) / 32768;
#endif
    if (scaled > INT16_MAX) scaled = INT16_MAX;
    if (scaled < INT16_MIN) scaled = INT16_MIN;
    *output = (int16_t)scaled;
    return 0;
}

#ifdef REPO_BRIDGE_TEST_MAIN
#include <assert.h>
int main(void)
{
    int16_t output = 0;
    assert(ventu_gain_q15(1000, 32768, &output) == 0 && output == 1000);
    assert(ventu_gain_q15(-1000, 32768, &output) == 0 && output == -1000);
    assert(ventu_gain_q15(20000, 131072, &output) == 0 && output == INT16_MAX);
    assert(ventu_gain_q15(-20000, 131072, &output) == 0 && output == INT16_MIN);
    assert(ventu_gain_q15(10, -1, &output) != 0);
    assert(ventu_gain_q15(10, 32768, NULL) != 0);
    return 0;
}
#endif
