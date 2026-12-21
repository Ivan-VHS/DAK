#ifndef DAK_MORA_LAYOUT_CONTRACT_H
#define DAK_MORA_LAYOUT_CONTRACT_H

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MORA_LAYOUT_MAX 1000000.0

typedef struct {
    double panel_width;
    double content_width;
    int panel_collapsed;
} DakMoraSplitLayout;

/* Host-side desktop layout only; no kernel or display-device access.
 * Outputs are changed only after a complete valid plan. */
int dak_mora_split_layout(double available_width,
                          double preferred_panel_width,
                          double minimum_panel_width,
                          double maximum_panel_width,
                          double minimum_content_width,
                          double gap,
                          int panel_collapsed,
                          DakMoraSplitLayout *layout);

#ifdef __cplusplus
}
#endif

#endif
