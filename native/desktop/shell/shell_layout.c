#include "shell_layout.h"

int dak_shell_layout_resolve(int width, int height, dak_shell_layout *resolved)
{
    dak_shell_layout layout = {0};
    int panel_top;

    if (resolved == 0 || width < DAK_SHELL_MIN_WIDTH ||
        height < DAK_SHELL_MIN_HEIGHT || width > DAK_SHELL_MAX_EXTENT ||
        height > DAK_SHELL_MAX_EXTENT) {
        return 0;
    }

    layout.sidebar_width = width < 920 ? 160 : 208;
    layout.horizontal_margin = width < 920 ? 24 : 30;
    layout.content_x = layout.sidebar_width + layout.horizontal_margin;
    layout.content_width = width - layout.content_x - layout.horizontal_margin;
    if (layout.content_width <= 0) {
        return 0;
    }

    layout.card_count = width < 960 ? 2 : (width < 1280 ? 3 : 4);
    layout.card_gap = 14;
    layout.card_width = (layout.content_width -
        layout.card_gap * (layout.card_count - 1)) / layout.card_count;
    if (layout.card_width < 64) {
        return 0;
    }

    layout.header_height = 62;
    layout.hero_height = 112;
    layout.hero_y = height - layout.header_height - 148;
    layout.card_height = 112;
    layout.cards_y = layout.hero_y - 18 - layout.card_height;
    layout.panel_y = 24;
    layout.panel_gap = 16;
    panel_top = layout.cards_y - 18;
    layout.panel_height = panel_top - layout.panel_y;
    layout.panel_width = (layout.content_width - layout.panel_gap) / 2;

    if (layout.hero_y < 0 || layout.cards_y < layout.panel_y ||
        layout.hero_y - (layout.cards_y + layout.card_height) < 8 ||
        layout.panel_height < 52 || layout.panel_width < 64) {
        return 0;
    }

    *resolved = layout;
    return 1;
}
