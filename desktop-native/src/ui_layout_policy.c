#include "ui_layout_policy.h"

uint32_t dak_ui_resolve_grid_columns(uint32_t requested_columns,
                                     uint32_t viewport_width_px)
{
    if (requested_columns >= 1u && requested_columns <= 6u) {
        return requested_columns;
    }

    if (viewport_width_px < 560u) return 1u;
    if (viewport_width_px < 820u) return 2u;
    if (viewport_width_px < 1080u) return 3u;
    if (viewport_width_px < 1340u) return 4u;
    if (viewport_width_px < 1600u) return 5u;
    return 6u;
}
