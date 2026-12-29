# Pytyliki Teal Industrial v1

**Scope:** Pytyliki native workstation, Control Center, product site and authored brand/architecture graphics.  
**Status:** active product theme. The shared IVHS Triad remains unchanged.

## Five-color palette

| Token | Hex | Role |
|---|---|---|
| Dark Cyan | `#119da4` | Primary actions, selected controls, focus and key highlights |
| Cerulean | `#0c7489` | Secondary accent, structural lines and borders |
| Dark Teal | `#13505b` | Panels, cards and raised workstation surfaces |
| Black | `#040404` | Dark canvas, header and ink on the primary action |
| Dust Grey | `#d7d9ce` | Main text and the light-theme canvas |

The shared web tokens live in [`../site/teal-theme.css`](../site/teal-theme.css); the native Win32 semantic mapping lives in [`../src/mora_theme.h`](../src/mora_theme.h) and [`../src/ui_theme.h`](../src/ui_theme.h). Machine-readable values are in [`pytyliki-teal-theme-v1.json`](pytyliki-teal-theme-v1.json).

## Composition

Use Black as the dark foundation, Dark Teal for major work surfaces, and Cerulean for restrained borders. Dark Cyan marks the active path: primary buttons, keyboard focus, selected states and key data labels. Dust Grey carries text and high-contrast light surfaces.

The light profile reverses the canvas and ink: Dust Grey page, near-white derived panels, Black body text and Dark Teal actions with Dust Grey action text.

## Contrast and semantics

- Dust Grey on Dark Teal: **6.32:1**.
- Black on Dark Cyan: **6.23:1**.
- Dark Teal on Dust Grey: **6.32:1**.
- Black on Dust Grey: **14.36:1**.
- Cerulean is a structural accent, not small text on Black.
- Error, warning, success and information colors remain owned by diagnostic/status domains. A brand refresh must not change what a measured or safety state means.
- Audio waveforms, spectral plots, processor measurements and user-provided media keep their domain colors.

## Component rules

Buttons use Dark Cyan with Black text for the primary action. Secondary actions use a transparent or Dark Teal surface with a Cerulean edge. Pressed controls move to Dark Teal; disabled controls retain a visible label and shape. Focus is a 2 px Dark Cyan ring in the dark profile and a Dark Teal ring in the light profile.

Keep the existing layout, keyboard navigation, hit targets, reduced-motion behavior and public interfaces unchanged while applying the theme.
