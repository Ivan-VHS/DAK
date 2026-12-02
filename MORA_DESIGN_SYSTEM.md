# Mora Revival · DAK Design System

**Canonical source:** `mora/theme.json` · **Schema:** `mora.theme.v1` · **Maintainer:** Ivan-VHS.

Mora is the shared desktop identity of the Ivan-VHS application family. DAK owns the workspace frame, wallpaper, app catalogue, status area, dock and app presentation. Native tools keep their specialist layouts and data meaning while sharing semantic surfaces, spacing, typography, focus, motion and a restrained material language.

## Visual direction

Mora Revival combines a near-black graphite foundation, neutral white/silver content, a single warm-gold action accent and quiet walnut/glass depth. The background folds are a low-contrast material cue rather than a full-screen colour field. Strong contrast belongs to the active task; decorative structure recedes behind windows, labels and data.

Target composition is roughly 65% dark structure, 30% neutral content/surfaces and no more than 5% bright gold emphasis. Imported media, waveform data, photos, application artwork and user content keep their own colours. Applications share the shell accent, while semantic status remains distinct and explicitly labelled.

## Semantic palette

| Token | Value | Role |
|---|---|---|
| Page | `#050505` | Desktop background |
| Surface | `#101010` | Primary panel |
| Elevated | `#171717` | Secondary panel |
| Text | `#FFFFFF` | Main copy |
| Secondary | `#E5E5E5` | Supporting copy |
| Muted | `#A6A6A6` | Metadata |
| Brand | `#FFD700` | Primary action / selection accent |
| Brand hover / focus | `#FFE6A3` | Hover and keyboard focus |
| Brand text | `#080808` | Text on gold |
| Border | `#343434` | Structural edge |
| Selection | `#2B2200` | Selected surface |
| Danger | `#E35D5B` | Critical/destructive status |

Normal text targets WCAG AA contrast (4.5:1); primary body copy targets 7:1 where practical. Colour never carries status alone: warning, success and critical states keep explicit labels and icons.

`mora/theme.json` is the canonical versioned token source. It contains one palette, `duck`. Legacy theme preferences normalize to this profile; no theme-cycling control is exposed in the shell.

## Composition and geometry

- Preserve the centered workspace with a time/context panel, a clear application field and a compact right-side widget column; reflow to two columns and then one column as available width narrows.
- Keep cards dark and opaque enough for text; translucent glass is progressive enhancement, not a prerequisite for contrast.
- Keep the wallpaper folds subtle and low-contrast. Gold edge light is a highlight, not a solid wallpaper fill.
- Use 4/8/12/16/24/32/48 px spacing; 22 px windows, 16 px cards and 10–12 px controls.
- Interactive targets are at least 44 × 44 px where platform geometry allows. Preserve visible focus, labels, tab order, Escape handling, native DPI and text scaling.
- Keep dock and status controls reachable on narrow displays; desktop content scrolls rather than clipping off-screen.

## Motion

Use low-amplitude feedback: 80–140 ms for direct interaction, 160–240 ms for panel changes and 260–380 ms for context changes. Avoid strobing, perpetual ambient motion or large layout shifts. Reduced Motion disables nonessential animation and scroll-driven effects; Eco uses an opaque low-cost surface.

## Integration contract

`mora/theme.json` is canonical. Native adapters preserve semantic roles and contrast and read only local theme assets. The primary desktop surface remains a host-native Qt 6 Widgets application; the browser implementation is a reference/compatibility preview and does not become an embedded runtime for native app windows. DAK remains distinct from the DuckOS kernel desktop; launching user processes and kernel-owned compositor/input/accessibility services remain separate capability work.
