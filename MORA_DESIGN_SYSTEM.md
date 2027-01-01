# Mora Design System

**Canonical source:** DAK / Mora · **Schema:** `mora.theme.v1` · **Maintainer:** Ivan-VHS.

Mora is the shared desktop identity for the Ivan-VHS application family. The shell owns wallpaper, workspace navigation, application catalogue, status area and app presentation. Each native tool keeps its specialist layout and product indicators while sharing semantic surfaces, spacing, typography, focus, motion and a restrained material language.

## Visual direction

Mora uses one fixed DAK palette: black structural surfaces, white content and DAK yellow for selection, focus and primary action. The desktop keeps a deep, near-black radial workspace with a restrained vertical fold rhythm; folds use tonal black, graphite, white highlights and yellow edge light. The palette is not user-switchable and the shell does not retain alternate Amber, Dark or Light modes.

The target composition is approximately 65% black, 25% white/graphite and 10% yellow. These are visual balance targets, not a requirement to recolor imported media or user content. Application identities share the same yellow accent; application meaning comes from names, glyphs and labels rather than a rainbow of per-app colors.

The standard workspace remains visually stable at the centre. Secondary content and controls are arranged symmetrically around it; decorative treatment never obscures task content.

## Semantic palette

| Token | Value | Role |
|---|---|---|
| Page | `#080808` | Desktop background |
| Surface | `#151515` | Primary panel |
| Elevated | `#242424` | Secondary panel |
| Text | `#FFFFFF` | Main copy |
| Secondary | `#E5E5E5` | Supporting copy |
| Muted | `#A6A6A6` | Quiet metadata |
| Brand | `#FFD400` | Primary action and selection |
| Brand hover / focus | `#FFE45C` | Hover and keyboard focus |
| Brand text | `#080808` | Text on yellow |
| Secondary accent | `#FFD400` | Shared application accent |
| Border | `#3A3A3A` | Structural edge |
| Selection | `#3A3100` | Selected surface |
| Alert | `#FFD400` | Alert marker, accompanied by text and an icon |

Normal text and controls target WCAG AA contrast (4.5:1); primary body copy targets 7:1 where practical. Meaning is never communicated through hue alone: alert, warning and critical states retain explicit labels, icons and text.

`mora/theme.json` is the canonical, versioned token source. It contains exactly one palette, `DAK`. Saved legacy theme preferences are normalized to this profile; the shell has no theme-cycling control.

## Composition and geometry

- Build a central radial anchor using a stable circular field and concentric edge detail.
- Repeat vertical folds with a consistent interval; align columns, dividers and background texture to that rhythm.
- Balance secondary controls around the core, leaving the working surface open and legible.
- Keep dark surfaces distinguishable through a warm rim, tonal gradient or controlled highlight.
- Use material cues selectively: draped fabric, natural wood, brushed metal, muted glass and paper.
- Foreground controls stay crisp; background structure may soften with distance.
- Keep top controls compact and grouped. Put progress, discrete ticks and critical markers at the lower boundary instead of floating over work content.

## Motion

Use predictable low-amplitude transitions with `ease-in-out`: 80–140 ms for focus and direct feedback, 160–240 ms for panel changes and 260–380 ms for context changes. Avoid random movement, strobing, flashing gradients and perpetual ambient motion.

A stable centre may frame peripheral markers. Progress uses a linear track and discrete ticks with an explicit position; state must also be represented semantically.

OS reduced-motion preferences override decorative movement. Disable nonessential transitions and replace smooth scrolling with immediate navigation when reduced motion is requested. The Eco profile suppresses expensive visual effects.

## Geometry, scale and interaction

- Spacing follows 4, 8, 12, 16, 24 and 32 px.
- Window corners: 18–24 px; cards: 14–18 px; controls: 9–12 px.
- Interactive targets are at least 44 × 44 px where the platform allows.
- Preserve visible keyboard focus, labels, tab order, Escape handling, native DPI and text scaling.
- Keep the centre stable as layouts reflow; at narrow widths, collapse columns instead of shrinking text or hit areas.

## Integration contract

`mora/theme.json` is the canonical token source. Native adapters may expose toolkit-specific names but must preserve semantic roles and contrast. The shell may read local theme assets; it must not fetch CSS or theme data from a remote server at runtime.

The Qt 6 Widgets application has two explicit presentation modes. Host preview uses real top-level host windows; Duck-native mode selects Qt's Wayland QPA against the DAK compositor's private session socket and presents Mora as a full-screen desktop surface, without host X11 or window-manager fallback. The shell does not embed Qt WebEngine, WebView, HTML or browser-rendered application windows. The native shell reads the shared local catalogue and never executes manifest-provided command strings.

The browser implementation remains available as a reference/compatibility preview, not as the native desktop. The Qt host adapter is still distinct from the completed Duck kernel desktop: the strict Wayland entry path is implemented, but Stage 1 does not launch user processes, and DAK-owned display/input providers, a kernel-backed compositor adapter, font stack, accessibility bridge and capability broker remain separate promotion gates. See [Mora ↔ Duck Native Graphics Session v1](docs/MORA_DUCK_NATIVE_SESSION_V1.md).


## Shared cursor language

DAK Signal is the default pointer language across Mora and the DAK desktop session. The 16-role family is defined in `mora/cursors/integration.v1.json`; SVG masters under `mora/cursors/source/` are the visual source of truth. Mora web surfaces import `mora/cursors/web/cursors.css`, while native applications inherit the current user's operating-system cursor scheme. Controls must keep semantic cursor roles (text, link, help, busy, precision, move and resize) rather than forcing a single pointer shape across the whole application. The Mora installer applies the current-user theme by default and preserves the previous scheme for uninstall rollback.
