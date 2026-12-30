#ifndef PYTYLIKI_UI_THEME_H
#define PYTYLIKI_UI_THEME_H

/* MORA v3 presentation tokens for the native Win32 workstation.
 * Hardware telemetry remains cyan and source-specific in its own domain adapter.
 * Include after windows.h so RGB is defined.
 */
#define PL_UI_WINDOW_BG       RGB(11,12,14)
#define PL_UI_PANEL_BG        RGB(24,27,32)
#define PL_UI_HEADER_BG       RGB(21,24,29)
#define PL_UI_PRIMARY         RGB(255,214,0)
#define PL_UI_PRIMARY_HOVER   RGB(255,241,163)
#define PL_UI_PRIMARY_DOWN    RGB(205,175,0)
#define PL_UI_DANGER          RGB(225,116,112)
#define PL_UI_DANGER_HOVER    RGB(242,142,136)
#define PL_UI_DANGER_DOWN     RGB(170,69,65)
#define PL_UI_BORDER          RGB(58,61,67)
#define PL_UI_TEXT            RGB(244,244,240)
#define PL_UI_MUTED_TEXT      RGB(166,171,179)
#define PL_UI_DISABLED_BG     RGB(37,42,50)
#define PL_UI_DISABLED_TEXT   RGB(157,150,140)
#define PL_UI_FOCUS           RGB(255,214,0)
#define PL_UI_TELEMETRY       RGB(119,200,208)
#define PL_UI_SELECTION       RGB(58,48,0)
#define PL_UI_BEVEL_LIGHT     RGB(60,54,46)
#define PL_UI_BEVEL_DARK      RGB(0,0,0)
#define PL_UI_MINIMUM_TARGET_PX 44
#define PL_UI_FOCUS_RING_WIDTH_PX 2
#define PL_UI_BEVEL_TOP        RGB(255,255,255)
#define PL_UI_BEVEL_BOTTOM     RGB(0,0,0)

#endif /* PYTYLIKI_UI_THEME_H */
