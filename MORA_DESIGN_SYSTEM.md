# Mora Design System

**Canonical source:** DuckOS / Mora · **Schema:** `mora.theme.v1` · **Maintainer:** Ivan-VHS.  
**Palette set:** Obsidian Solar, Graphite Gold, Ivory Signal, Carbon Signal and Slate Signal.

Mora is the shared desktop identity for the Ivan-VHS application family. The shell owns wallpaper, workspace navigation, application catalogue, status area and app presentation. Each native tool keeps its specialist layout and product indicators while sharing semantic surfaces, spacing, typography, focus, motion and a restrained material language.

## Visual direction

The default desktop palette is **Obsidian Solar**: near-black graphite, clean white and a focused solar-yellow action accent. All five presets stay inside the same black, white, neutral-grey and yellow family. They vary luminance, surface depth and yellow intensity rather than introducing unrelated cyan, green, purple, red or brown hues. Depth comes from light, shadow and edge contrast; task content stays more prominent than decoration.

The standard workspace remains visually stable at the centre. Secondary content and controls are arranged symmetrically around it; decorative treatment never obscures task content.

## Semantic palettes

`mora/theme.json` is the canonical source for five complete semantic palettes. Users can change the active palette in **Control → Цветовая палитра**; the choice is applied immediately and persisted in the local preference profile. The compact palette control in the status bar cycles through the same five presets.

| Palette | Core colors | Visual role |
|---|---|---|
| **Obsidian Solar** | Graphite black · clean white · solar yellow | High-contrast default workspace |
| **Graphite Gold** | Charcoal · cool white · golden yellow | Dense dark workspace with a restrained gold accent |
| **Ivory Signal** | Soft ivory · charcoal · ochre yellow | Bright workspace with dark, readable controls |
| **Carbon Signal** | Deep black · silver white · lemon yellow | Maximum-dark creative workspace |
| **Slate Signal** | Slate graphite · cool white · muted yellow | Neutral low-glare workspace |

Each palette defines the same roles: page, surface, elevated surface, primary/secondary/muted text, brand and hover colors, on-brand text, secondary accent and its foreground, border, selection, danger and on-danger foreground. Components must consume semantic roles rather than hard-coded palette colors.

Normal text and controls target WCAG AA contrast (4.5:1); primary body copy targets 7:1 or higher. The automated design-system contract checks every palette's text, secondary text, muted text, main action, secondary action and danger contrast. Meaning is never communicated through hue alone. Status and destructive states also use labels, icons and explicit confirmation; yellow remains the only chromatic accent.

Saved identifiers remain stable: `dark` maps to **Carbon Signal** (`amethyst`), `light` maps to **Ivory Signal** (`arctic`), and the former `amber` identifier now selects **Graphite Gold**. The previous non-neutral palette colors are intentionally retired.

## Composition and geometry

- Build a central radial anchor using a stable circular field and concentric edge detail.
- Repeat vertical folds with a consistent interval; align columns, dividers and background texture to that rhythm.
- Balance secondary controls around the core, leaving the working surface open and legible.
- Keep dark surfaces distinguishable through a neutral rim, tonal gradient or yellow highlight.
- Use material cues selectively: black and white surfaces, brushed metal, muted glass and yellow edge details.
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

`mora/theme.json` is the portable token source. Native adapters may expose toolkit-specific aliases, but must preserve the same semantic values and contrast. Applications must not fetch CSS or theme data from a network at runtime.

## Unified web and native catalogue

## Optional Mora Belle profile

Mora Belle is an optional fourth shell palette, not a replacement for Mora Amber. It uses blush, ivory, muted plum and sage semantic tokens from `mora/theme.json`. Scalloped edges, lace-like linework, bows and flower medallions are decorative framing only: they must never overlap content, hide state, reduce contrast or shrink interaction targets. Keyboard focus, WCAG AA contrast, text scaling and reduced-motion behavior remain mandatory. The original Amber, Dark and Light profiles remain available.
