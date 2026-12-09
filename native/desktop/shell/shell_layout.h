#ifndef DAK_SHELL_LAYOUT_H
#define DAK_SHELL_LAYOUT_H

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SHELL_MIN_WIDTH 800
#define DAK_SHELL_MIN_HEIGHT 520
#define DAK_SHELL_MAX_EXTENT 16384

typedef struct dak_shell_layout {
    int sidebar_width;
    int horizontal_margin;
    int content_x;
    int content_width;
    int card_count;
    int card_gap;
    int card_width;
    int header_height;
    int hero_y;
    int hero_height;
    int cards_y;
    int card_height;
    int panel_y;
    int panel_gap;
    int panel_width;
    int panel_height;
} dak_shell_layout;

/* Resolve a bounded two/three/four-column workspace layout. Output is unchanged on failure. */
int dak_shell_layout_resolve(int width, int height, dak_shell_layout *resolved);

#ifdef __cplusplus
}
#endif

#endif
