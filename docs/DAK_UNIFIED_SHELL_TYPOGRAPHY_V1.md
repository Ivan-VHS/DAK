# DAK unified shell typography standard v1

## Purpose

MORA, DAK Desktop, DAK Mobile and their standalone preview surfaces must remain legible on small phones, tablets, laptops, high-density displays and large monitors. The interface must keep its hierarchy without relying on microscopic labels or oversized display text.

## Type scale

- The browser/system default remains the base size. Shell styles use rem for text so browser zoom, operating-system text preferences and shell scale remain effective.
- Body and primary reading text use a 1rem baseline (normally 16 CSS px).
- Secondary metadata, badges, timestamps and helper labels must not be authored below 0.75rem (normally 12 CSS px).
- Interactive labels should normally use at least 0.875rem (normally 14 CSS px).
- Heading sizes remain responsive and bounded; clocks and numeric dashboards must fit their containing surface.
- Fixed pixel values are reserved for geometry, icons and rendering mechanics, not for shrinking text.

## Platform rules

- Use system font stacks with Cyrillic and CJK fallbacks. No shell depends on a remote font stylesheet or network access to render text.
- Script/display fonts are limited to short decorative accents. Navigation, body text, controls, tables, diagnostics and code remain in a high-legibility UI or monospace family.
- Desktop shell zoom and mobile text scale may enlarge the UI from 100% through 160%; persisted values below 100% are normalized to 100% so a saved preference cannot make labels unreadable.
- Mobile safe areas, browser text adjustment and device viewport declarations remain enabled.
- Native Qt surfaces inherit the platform font family, use a readable 10.5 pt minimum baseline and retain native high-DPI scaling. Display numerals use bounded sizes instead of fixed poster-scale values.
- Native controls intended for direct interaction use a 44 logical-pixel minimum height where practical.
- Tk surfaces follow the display's reported DPI and use readable UI and monospace sizes.

## Accessibility and layout

- Text must wrap or truncate with a discoverable full value; it must not overflow its panel or be hidden behind a dock.
- Do not increase letter spacing on small labels to the point that words become difficult to scan.
- Respect reduced-motion settings. Motion preferences never reduce text contrast or size.
- Do not force a 16px physical font size on users whose browser/system default differs; relative scaling must preserve user-selected text preferences.

## Verification

Run:

    python -m unittest tests.test_shell_typography -v

The tests check minimum text sizes, offline-safe font loading, device viewport declarations, scale bounds, native font corrections and valid theme tokens. They do not replace screenshot inspection on actual hardware or prove native compositor, GPU or driver behavior.
