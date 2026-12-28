#ifndef DAK_MORA_WINDOW_CONSTRAINTS_H
#define DAK_MORA_WINDOW_CONSTRAINTS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t dak_mora_window_clamp_dimension(
    int requested,
    uint32_t fallback,
    uint32_t minimum,
    uint32_t maximum
);

#ifdef __cplusplus
}
#endif

#endif
