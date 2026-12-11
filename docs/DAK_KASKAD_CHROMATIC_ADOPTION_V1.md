# Kaskad Chromatic Harmony adoption — DAK

**Status:** repository-specific integration profile v1.0.0  
**Canonical theory:** [Kaskad Chromatic Harmony v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/KASKAD_CHROMATIC_HARMONY_THEORY_V1.md)  
**Machine profile:** [kaskad-chromatic-adapter.v1.json](../design-system/kaskad-chromatic-adapter.v1.json)

## Scope and palette ownership

MORA desktop shell, native compositor/window-manager surfaces and browser preview. The existing MORA theme/token provider remains the token authority. IVHS Triad 22 is the shared base contract; this adapter adds perceptual geometry, hue relations, contrast checks and constrained palette optimization without silently replacing local product tokens.

## Semantic role bindings

- **page:** MORA page token.
- **surface:** MORA elevated surfaces.
- **text:** MORA foreground tokens.
- **brand:** DAK/IVHS accent.
- **focus:** native focus ring.
- **status:** system-subsystem status provider.

## Non-recolorable domain information

- Preserve window/compositor lifecycle.
- Preserve hardware and GPU telemetry.
- Preserve security prompts and critical system states.
- Preserve user media and app-owned content.
- Keep status meaning paired with text, icon, shape or pattern.
- Treat hue as undefined when OKLab chroma C ≤ 0.0001; do not force neutral colors onto a hue circle.
- Verify actual foreground/background contrast: 4.5:1 normal text and 3:1 large text.
- KCH's weighted score is a context-specific decision aid, not an objective proof of beauty.

## Forge Shells adaptation

MORA remains the single desktop shell. OBSIDIAN_MONOLITH is a home/workspace hero, CRYO_ATLAS groups settings, VOID_CATHEDRAL is for sourced vertical metrics, AMBER_FURNACE is a real intensity visualization only, and BRUTAL_PRISM is non-interactive decoration.

Selected archetypes: OBSIDIAN_MONOLITH, AMBER_FURNACE, CRYO_ATLAS, VOID_CATHEDRAL, BRUTAL_PRISM. The uploaded source marks its Reaper/.ka syntax as reconstructed; it is a design sketch until checked against the reference runtime. Fault/busy/calm states must come from the real domain provider, never from load percentage alone.

Glass budget: 18 px target; hard cap 48 px then frost/opaque fallback. Never blur text, menus, dialogs or precision controls.

## Acceptance checks

MORA preview/native token parity, native-host smoke test, keyboard focus, DPI scaling, reduced motion and contrast of real foreground/background pairs.

The JSON profile is the machine-readable adapter contract. Canonical equations and model definitions remain owned by Kaskad; this repository owns its role mapping, local token source and domain-specific regression checks.
