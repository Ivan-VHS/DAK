#ifndef DAK_DESKTOP_PALETTE_H
#define DAK_DESKTOP_PALETTE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dak_desktop_palette {
    const char *window_background;
    const char *panel_background;
    const char *raised_background;
    const char *foreground;
    const char *secondary_foreground;
    const char *muted_foreground;
    const char *border;
    const char *accent;
    const char *accent_hover;
    const char *accent_foreground;
    const char *danger;
    const char *selection;
} dak_desktop_palette;

/* Host desktop palette only; this is not a kernel theme or compositor API. */
const dak_desktop_palette *dak_desktop_default_palette(void);

#ifdef __cplusplus
}
#endif

#endif
