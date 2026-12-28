#include "mora_window_constraints.h"

uint32_t dak_mora_window_clamp_dimension(
    int requested,
    uint32_t fallback,
    uint32_t minimum,
    uint32_t maximum
)
{
    uint32_t value;

    if (minimum == 0u || maximum < minimum) return 0u;
    value = requested > 0 ? (uint32_t)requested : fallback;
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}
