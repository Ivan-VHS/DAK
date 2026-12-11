#include "mora_layout_contract.h"

#include <math.h>
#include <stddef.h>

static int finite_between(double value, double minimum, double maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static double clamp_value(double value, double minimum, double maximum) {
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

int dak_mora_split_layout(double available_width,
                          double preferred_panel_width,
                          double minimum_panel_width,
                          double maximum_panel_width,
                          double minimum_content_width,
                          double gap,
                          int panel_collapsed,
                          DakMoraSplitLayout *layout) {
    DakMoraSplitLayout result;
    double available_panel_maximum;
    double effective_panel_maximum;

    if (layout == NULL ||
        !finite_between(available_width, 0.0, DAK_MORA_LAYOUT_MAX) ||
        !finite_between(preferred_panel_width, 0.0, DAK_MORA_LAYOUT_MAX) ||
        !finite_between(minimum_panel_width, 0.0, DAK_MORA_LAYOUT_MAX) ||
        !finite_between(maximum_panel_width, 0.0, DAK_MORA_LAYOUT_MAX) ||
        !finite_between(minimum_content_width, 0.0, DAK_MORA_LAYOUT_MAX) ||
        !finite_between(gap, 0.0, 256.0) ||
        minimum_panel_width > maximum_panel_width ||
        (panel_collapsed != 0 && panel_collapsed != 1)) {
        return 0;
    }

    if (panel_collapsed) {
        if (available_width < minimum_content_width) return 0;
        result.panel_width = 0.0;
        result.content_width = available_width;
        result.panel_collapsed = 1;
        *layout = result;
        return 1;
    }

    available_panel_maximum = available_width - gap - minimum_content_width;
    if (!isfinite(available_panel_maximum) ||
        available_panel_maximum < minimum_panel_width) {
        return 0;
    }

    effective_panel_maximum = maximum_panel_width;
    if (available_panel_maximum < effective_panel_maximum) {
        effective_panel_maximum = available_panel_maximum;
    }

    result.panel_width = clamp_value(preferred_panel_width,
                                     minimum_panel_width,
                                     effective_panel_maximum);
    result.content_width = available_width - gap - result.panel_width;
    result.panel_collapsed = 0;
    if (!isfinite(result.content_width) ||
        result.content_width < minimum_content_width) {
        return 0;
    }

    *layout = result;
    return 1;
}
