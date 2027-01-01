# VentuSample Lobster Noir — Visual Theme v1

**Status:** default Qt workstation colorway.  
**Scope:** application shell, navigation, forms, component surfaces, dialogs, focus and brand artwork.  
**Does not change:** DSP behavior, render identity, audio formats, waveform values, spectral measurements, metering semantics or export contracts.

## Palette

| Token | Hex | Native UI role |
|---|---|---|
| Coffee Bean | `#200C0C` | Raised panels, cards and editor surfaces |
| Lobster Pink | `#E95D5B` | Primary action, focus ring, selected emphasis and brand highlight |
| Black | `#0A0809` | Main page, deep canvas and ink on coral |
| Night Bordeaux | `#560E11` | Pressed/selected surface, deep action and danger treatment |
| Graphite | `#443D3E` | Secondary outlines, dividers and quiet structure |
| Foreground | `#FFFFFF` | Text and icons on dark surfaces |

The five brand colors are the exact supplied values. White is the neutral foreground needed for readable text on the dark surfaces.

## Semantic mapping

- **Page:** Black.
- **Raised surface:** Coffee Bean.
- **Primary / focus:** Lobster Pink.
- **Pressed / selected / danger surface:** Night Bordeaux.
- **Quiet border:** Graphite.
- **Text on dark surfaces:** White.
- **Text on Lobster Pink:** Black.
- **Text on Night Bordeaux:** White.

The app uses one semantic palette source in `src/mora_theme.hpp`; Qt Widgets styling consumes those roles from `MainWindow::applyTheme()`. Dialogs opt into shared heading, subtitle, note and primary-action object names rather than carrying independent brand colors. The top brand stripe and animated drapery use the five-color identity.

## Accessibility and audio integrity

- White text on Black, Coffee Bean and Night Bordeaux remains high contrast.
- Black text on Lobster Pink exceeds the 4.5:1 normal-text contrast target.
- Lobster Pink is used for keyboard focus and important control emphasis.
- Status always retains a visible label or other non-color cue.
- Graphite is a quiet decorative border, not the sole indicator of focus or selection.
- Waveforms, spectral plots, peak/RMS/LUFS measurements and other audio-derived graphics preserve their signal meaning; this palette styles the workstation chrome around them, not the measured data.
- Reduced-motion and eco-visual preferences remain unchanged.

## Compatibility

Lobster Noir is the new default. Existing explicit Light and Dark preferences remain selectable. A saved value of the previous first-run Imperial theme migrates to Lobster Noir; the legacy Imperial, Mora, Light and Dark entries remain available in the theme selector, and the existing `MORA_THEME_MODE` override continues to work.

## Verification

The native palette contract is covered by `tests/test_ui_materials.cpp`; the contrast and UX contract is covered by `tests/test_ui_ux_40026.cpp`. Build the Qt workstation and run CTest using the commands in the root README to verify the target platform.
