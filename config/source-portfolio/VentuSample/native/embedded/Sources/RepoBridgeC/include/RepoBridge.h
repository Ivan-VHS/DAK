#ifndef VENTU_EMBEDDED_DSP_BRIDGE_H
#define VENTU_EMBEDDED_DSP_BRIDGE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* gain_q15 is bounded to [0, 4.0] in Q15 representation. */
int ventu_gain_q15(int16_t sample, int32_t gain_q15, int16_t *output);
#ifdef __cplusplus
}
#endif
#endif
