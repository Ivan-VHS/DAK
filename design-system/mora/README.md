# Mora Unified Graphical System

Mora is the single graphical system for the Ivan-VHS application family. DAK owns the shell and canonical host; each product owns its specialist information architecture, domain state and application palette.

## Canonical files

- `mora/theme.json` — canonical DAK shell palette and base geometry.
- `design-system/mora/mora-system.v2.json` — full visual, interaction, material, accessibility and repository-integration contract.
- `dak/ui/mora_visual_policy_v1.rpr` — Reaper-owned semantic mapping for shell palette, materials, viewport behavior and bounded motion.
- `design-system/mora/mora-system.css` — shared browser/reference primitives.
- `design-system/mora/mora-native.qss` — shared Qt 6 Widgets theme, with values injected from `mora/theme.json`.
- `desktop-native/src/mora_theme.hpp` — native loader used by the Qt desktop host.

Legacy files such as `design-system/dak-mora-2027.json` and `design-system/mora-visual-tokens.v1.*` are compatibility snapshots. New surfaces must not establish a competing source of truth.

## One system, specialist products

Every application inherits Mora's window chrome, surface grammar, spacing scale, typography roles, corner geometry, focus treatment, accessible target sizes, motion policy and material depth. The product keeps its own navigation, workbench layout, data density, domain-specific visualizations and existing brand palette. This prevents visual fragmentation without flattening Reaper, Pytyliki, OPlague, VentuSample, Kaskad, Ynifed, MEMENTO, SAM or Kungen into generic look-alike apps.

The DAK shell uses black structural surfaces, white content and signal yellow for primary action, focus and selection. Product accents remain inside their own application-owned work surfaces. Status, warning and critical meaning uses semantic roles plus a label or icon; imported media and data-series colors are never recolored.

## Material and interaction rules

Mora follows Future Luminous Functionalism: tactile matte foundations, a small number of layered surfaces, soft relief, controlled directional highlights, grounded low-contrast shadows and physically legible controls. Glass is reserved for at most one contextual overlay and must degrade to an opaque surface. Ambient glow, perpetual motion, arbitrary blur and decorative noise are not part of the base renderer.

Use a 4 px spacing scale (4/8/12/16/24/32), 44 px minimum interactive targets, visible keyboard focus, native DPI/text scaling and explicit reduced-motion/Eco behavior. Reflow navigation and columns before shrinking text or hit targets.

## Native and browser renderers

The Qt host loads `mora-native.qss` locally from the package root and substitutes palette values read from `mora/theme.json`. No theme or CSS is downloaded at runtime. The browser desktop remains a reference surface and loads `mora-system.css` after its product styles so shared rules are authoritative. QML/native adapters mirror the canonical token roles.

The Reaper policy is the semantic source for its language-level view of these visual contracts. It does not itself draw pixels or prove that Qt, QML, browser or the kernel compositor has passed renderer qualification. Each renderer remains independently tested.

## Repository integration

Each repository carries `integrations/mora/visual-adapter.v1.json`. It records the canonical source, inherited design responsibilities, palette ownership, renderer boundary and verification state. Existing window profiles continue to decide whether an app is a native top-level window or an embedded workbench; the visual adapter does not override that choice.

An adapter declaration is a contract, not proof that every screen has already been migrated. Use its maturity field honestly and qualify each renderer with its own tests.
