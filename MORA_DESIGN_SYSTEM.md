# Mora Design System

**Canonical source:** DuckOS / Mora · **Schema:** `mora.theme.v1` · **Maintainer:** Ivan-VHS.  
**Palette set:** Obsidian Solar, Graphite Gold, Ivory Signal, Carbon Signal and Slate Signal.

Mora is the shared desktop identity for the Ivan-VHS application family. The shell owns wallpaper, workspace navigation, application catalogue, status area and app presentation. Each native tool keeps its specialist layout and product indicators while sharing semantic surfaces, spacing, typography, focus, motion and a restrained material language.

## Visual direction

Mora uses one fixed DuckOS palette: soft graphite structure, warm white content and a muted duck-yellow accent for selection, focus and primary action. The desktop keeps a quiet radial workspace with low-contrast original folds and a central application grid. The palette is not user-switchable and the shell does not retain alternate Amber, Dark or Light modes.

The target composition is approximately 65% black, 25% white/graphite and 10% yellow. These are visual balance targets, not a requirement to recolor imported media or user content. Application identities share the same yellow accent; application meaning comes from names, glyphs and labels rather than a rainbow of per-app colors.

The standard workspace remains visually stable at the centre. Secondary content and controls are arranged symmetrically around it; decorative treatment never obscures task content.

## Semantic palettes

| Token | Value | Role |
|---|---|---|
| Page | `#0E0F0D` | Desktop background |
| Surface | `#191A17` | Primary panel |
| Elevated | `#252721` | Secondary panel |
| Text | `#F5F4EF` | Main copy |
| Secondary | `#E7E5DC` | Supporting copy |
| Muted | `#A6A69D` | Quiet metadata |
| Brand | `#D6BE65` | Primary action and selection |
| Brand hover / focus | `#E6D48B` | Hover and keyboard focus |
| Brand text | `#0E0F0D` | Text on yellow |
| Secondary accent | `#D6BE65` | Shared application accent |
| Border | `#3A3B35` | Structural edge |
| Selection | `#3E3825` | Selected surface |
| Alert | `#D6BE65` | Alert marker, accompanied by text and an icon |

Normal text and controls target WCAG AA contrast (4.5:1); primary body copy targets 7:1 where practical. Meaning is never communicated through hue alone: alert, warning and critical states retain explicit labels, icons and text.

`mora/theme.json` is the canonical, versioned token source. It contains exactly one palette, `duck`. Saved legacy theme preferences are normalized to this profile; the shell has no theme-cycling control.

## Composition and geometry

- Keep the app launcher centred and give it the strongest visual hierarchy; place clock and widgets in quieter side columns.
- Use original low-contrast folds and a restrained radial background; avoid bright gradients behind text.
- Represent applications with consistent, centred glyph tiles and readable labels rather than large promotional cards.
- Use Soft Glass sparingly: translucent graphite surfaces, a subtle border and modest blur, with flat content inside.
- Keep controls crisp and backgrounds quiet; depth comes from light separation, not heavy shadows.
- Keep top controls compact and grouped. Put progress, discrete ticks and critical markers at the lower boundary instead of floating over work content.

## Motion

Use restrained iOS-inspired motion without copying proprietary interface assets: 140–180 ms for direct feedback, 200–240 ms for app interactions and 260–300 ms for window transitions. Prefer a short ease-out curve with a slight spring, small scale/opacity changes and no exaggerated bouncing. Avoid random movement, strobing, flashing gradients and perpetual ambient motion.

A stable centre may frame peripheral markers. Progress uses a linear track and discrete ticks with an explicit position; state must also be represented semantically.

OS reduced-motion preferences and the Mora Reduce Motion setting override decorative movement. Disable nonessential transitions and smooth scrolling when reduced motion is requested. The Eco profile suppresses blur-heavy surfaces and background detail.

## Geometry, scale and interaction

Mora's browser workspace uses a searchable start menu, three local workspaces, a bottom dock, system quick controls, notifications and draggable application windows. Windows support focus/z-order, minimize, maximize/restore and close. File operations and terminal commands remain scoped to the virtual workspace until DuckOS supplies a permissioned native filesystem and process service.

Quick-panel indicators for Wi-Fi and Bluetooth are presentation-only; they do not toggle physical radios. The System Overview bars are simulated demo values, not kernel telemetry. Browser-side settings remain preferences, not hardware or kernel controls. See [Interactive Mora workspace](docs/MORA_INTERACTIVE_WORKSPACE.md) for the complete behavior and validation boundaries.

- Spacing follows 4, 8, 12, 16, 24 and 32 px.
- Window corners: 18–24 px; cards: 14–18 px; controls: 9–12 px.
- Interactive targets are at least 44 × 44 px where the platform allows.
- Preserve visible keyboard focus, labels, tab order, Escape handling, native DPI and text scaling.
- Use a font stack with broad Cyrillic coverage: Segoe UI, Noto Sans, Arial, then the system sans-serif fallback.
- Render Russian and Ukrainian glyph sets without substituting missing characters or changing the underlying app/file identifiers.
- The command palette, locale selector and dynamic window labels must remain keyboard and screen-reader discoverable.
- Keep the centre stable as layouts reflow; at narrow widths, collapse columns instead of shrinking text or hit areas.

## Typography

Mora keeps **Inter / Segoe UI / system sans-serif** for the main interface. The calligraphic set is an accent layer, not a replacement for controls, dense text or system status.

- Display / brand: **Lobster**, then **Pacifico** as an optional local fallback.
- Cyrillic handwritten accents: **Caveat**, **Marck Script** and **Bad Script**.
- Large expressive lettering: **Comforter** and **Comforter Brush**; use sparingly.
- Latin-only ornament: **Great Vibes**, **Alex Brush**, **Allura**, **Pinyon Script**, **Italianno**, **Parisienne** and **Herr Von Muellerhoff**. Apply only to Latin text.
- Code and numeric content keep their existing monospace/tabular treatment.

The CSS stacks reference locally installed font families and do not fetch Google Fonts at runtime. This preserves Mora's offline behavior. Until licensed font files are bundled with their original notices, missing families fall back to the browser's local generic fonts. The complete approved set and redistribution rules are in [Calligraphic Typography](docs/CALLIGRAPHIC_TYPOGRAPHY.md).

## Integration contract

`mora/theme.json` is the portable token source. Native adapters may expose toolkit-specific aliases, but must preserve the same semantic values and contrast. Applications must not fetch CSS or theme data from a network at runtime.

## Unified web and native catalogue

The optional TV mode adds geometry-based focus movement, browser Gamepad API input (D-pad/left stick and A/B/X/Y), large-card scaling, a high-contrast focus ring and short synthesized audio cues. It is not a native controller daemon, compositor or console firmware.

Rights Center previews metadata only. Signed entitlements, publisher content manifests, SHA-256 package checks, save attribution, transfer metadata and hash-chained audit events are verified through the native CLI when an explicit trusted public key is supplied. A trusted launch gate, device attestation, store account/revocation service and system-wide capture enforcement remain native work. See [Console navigation and content rights](docs/CONSOLE_AND_CONTENT_RIGHTS.md) for the exact maturity boundary.

