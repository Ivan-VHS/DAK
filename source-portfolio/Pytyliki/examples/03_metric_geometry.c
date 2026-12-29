/*
 * Purpose: use deterministic vector metrics through the public C API.
 * Build/run: cmake --build build --target pytyliki-example-metric-geometry
 * Expected marker: PYTYLIKI_EXAMPLE_METRICS:PASS
 */
#include "metric_geometry.h"

#include <math.h>
#include <stdio.h>

int main(void) {
    const double vector[2] = {3.0, 4.0};
    const double perpendicular[2] = {4.0, -3.0};
    const double origin[2] = {0.0, 0.0};
    double dot = 0.0;
    double norm = 0.0;
    double distance = 0.0;
    int orthogonal = 0;

    if (pl_metric_dot(vector, perpendicular, 2u, &dot) != 0 ||
        pl_metric_norm(vector, 2u, &norm) != 0 ||
        pl_metric_distance(vector, origin, 2u, &distance) != 0 ||
        pl_metric_is_orthogonal(vector, perpendicular, 2u, 1e-12,
                                &orthogonal) != 0) {
        fputs("metric operation rejected valid input\n", stderr);
        return 1;
    }

    if (fabs(dot) > 1e-12 || fabs(norm - 5.0) > 1e-12 ||
        fabs(distance - 5.0) > 1e-12 || orthogonal != 1) {
        fputs("metric result did not match the expected geometry\n", stderr);
        return 1;
    }

    printf("dot=%.1f norm=%.1f distance=%.1f orthogonal=%d\n",
           dot, norm, distance, orthogonal);
    puts("PYTYLIKI_EXAMPLE_METRICS:PASS");
    return 0;
}
