#include "dak_desktop_motion.h"

#include <stdio.h>

static int expect_duration(uint32_t requested, uint32_t flags, uint32_t expected)
{
    const uint32_t actual = dak_desktop_motion_duration_ms(requested, flags);
    if (actual == expected) return 1;

    (void)fprintf(stderr, "motion duration: requested=%u flags=%u expected=%u actual=%u\n",
                  (unsigned)requested, (unsigned)flags,
                  (unsigned)expected, (unsigned)actual);
    return 0;
}

int main(void)
{
    int passed = 1;
    passed &= expect_duration(0u, 0u, 0u);
    passed &= expect_duration(120u, 0u, 120u);
    passed &= expect_duration(900u, 0u, DAK_DESKTOP_MOTION_STANDARD_MAX_MS);
    passed &= expect_duration(40u, DAK_DESKTOP_MOTION_REDUCED, 40u);
    passed &= expect_duration(220u, DAK_DESKTOP_MOTION_REDUCED, 80u);
    passed &= expect_duration(320u, DAK_DESKTOP_MOTION_ECO, 80u);
    passed &= expect_duration(320u,
        DAK_DESKTOP_MOTION_REDUCED | DAK_DESKTOP_MOTION_ECO, 80u);
    passed &= expect_duration(25u, 0x80000000u, 25u);

    if (!passed) return 1;
    (void)puts("DAK desktop motion policy: PASS");
    return 0;
}
