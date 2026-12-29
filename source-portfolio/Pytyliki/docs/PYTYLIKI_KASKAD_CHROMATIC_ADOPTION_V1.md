# Kaskad Chromatic Harmony adoption — Pytyliki

**Status:** repository-specific integration profile v1.0.0  
**Canonical theory:** [Kaskad Chromatic Harmony v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/KASKAD_CHROMATIC_HARMONY_THEORY_V1.md)  
**Machine profile:** [kaskad-chromatic-adapter.v1.json](../design-system/kaskad-chromatic-adapter.v1.json)

## Scope and palette ownership

C11/Win32 workstation chrome, diagnostic panels, device inspection, CPU/memory telemetry. The existing src/mora_theme.h and native Win32 theme adapter remains the token authority. IVHS Triad 22 is the shared base contract; this adapter adds perceptual geometry, hue relations, contrast checks and constrained palette optimization without silently replacing local product tokens.

## Semantic role bindings

- **page:** existing Mora dark/light page.
- **surface:** header/panel tokens.
- **text:** primary/secondary text tokens.
- **brand:** existing theme action token.
- **focus:** existing focus token.
- **status:** stable diagnostic/status roles.

## Non-recolorable domain information

- Preserve CPU/memory/device measurements and processor telemetry cyan.
- Preserve diagnostic severity and stable diagnostic codes.
- Preserve logs, benchmark output and hardware identifiers.
- Preserve native keyboard, DPI and accessibility behavior.
- Keep status meaning paired with text, icon, shape or pattern.
- Treat hue as undefined when OKLab chroma C ≤ 0.0001; do not force neutral colors onto a hue circle.
- Verify actual foreground/background contrast: 4.5:1 normal text and 3:1 large text.
- KCH's weighted score is a context-specific decision aid, not an objective proof of beauty.

## Forge Shells adaptation

CRYO_ATLAS groups telemetry; OBSIDIAN_MONOLITH is for one primary metric. No glass behind live measurements or dense logs.

Selected archetypes: CRYO_ATLAS, OBSIDIAN_MONOLITH. The uploaded source marks its Reaper/.ka syntax as reconstructed; it is a design sketch until checked against the reference runtime. Fault/busy/calm states must come from the real domain provider, never from load percentage alone.

Glass budget: Opaque telemetry by default; navigation-only blur <=24 px with opaque fallback.

## Acceptance checks

C11/Win32 smoke checks, diagnostics, 100/150/200% DPI, keyboard-only navigation and actual text contrast.

The JSON profile is the machine-readable adapter contract. Canonical equations and model definitions remain owned by Kaskad; this repository owns its role mapping, local token source and domain-specific regression checks.
