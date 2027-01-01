#ifndef DUCKOS_DESKTOP_BOOTSTRAP_H
#define DUCKOS_DESKTOP_BOOTSTRAP_H

#include <stdint.h>

/* Initializes the allocation-free kernel desktop state without exposing its ABI. */
int duck_desktop_bootstrap_init(uint32_t width, uint32_t height);

#endif
