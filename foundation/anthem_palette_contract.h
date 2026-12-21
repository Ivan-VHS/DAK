#ifndef DAK_ANTHEM_PALETTE_CONTRACT_H
#define DAK_ANTHEM_PALETTE_CONTRACT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_ANTHEM_TEXT_CONTRAST 4.5
#define DAK_ANTHEM_FOCUS_CONTRAST 3.0
#define DAK_ANTHEM_MIN_TOUCH_PX 44U
typedef struct dak_anthem_palette {uint32_t surface,primary,secondary,muted,accent,focus;uint16_t minimum_touch_px;} dak_anthem_palette;
enum dak_anthem_palette_issue {DAK_ANTHEM_PALETTE_OK=0U,DAK_ANTHEM_PALETTE_NULL=1U<<0,DAK_ANTHEM_PALETTE_INVALID_COLOR=1U<<1,DAK_ANTHEM_PALETTE_PRIMARY_CONTRAST=1U<<2,DAK_ANTHEM_PALETTE_SECONDARY_CONTRAST=1U<<3,DAK_ANTHEM_PALETTE_MUTED_CONTRAST=1U<<4,DAK_ANTHEM_PALETTE_ACCENT_CONTRAST=1U<<5,DAK_ANTHEM_PALETTE_FOCUS_CONTRAST=1U<<6,DAK_ANTHEM_PALETTE_TOUCH_TARGET=1U<<7};
double dak_anthem_palette_contrast(uint32_t foreground,uint32_t background);
uint32_t dak_anthem_palette_validate(const dak_anthem_palette *palette);
#ifdef __cplusplus
}
#endif
#endif