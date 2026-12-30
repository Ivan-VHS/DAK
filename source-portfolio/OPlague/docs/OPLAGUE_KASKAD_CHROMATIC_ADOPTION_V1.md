# Kaskad Chromatic Harmony adoption — OPlague

**Status:** repository-specific integration profile v1.0.0  
**Canonical theory:** [Kaskad Chromatic Harmony v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/KASKAD_CHROMATIC_HARMONY_THEORY_V1.md)  
**Machine profile:** [kaskad-chromatic-adapter.v1.json](../design-system/kaskad-chromatic-adapter.v1.json)

## Scope and palette ownership

hardware inventory, drivers/packages, signatures, security reports and local inspection workbench. The existing OPlague domain palette and shared shell token adapter remains the token authority. IVHS Triad 22 is the shared base contract; this adapter adds perceptual geometry, hue relations, contrast checks and constrained palette optimization without silently replacing local product tokens.

## Semantic role bindings

- **page:** Imperial Noir workbench canvas.
- **surface:** opaque inventory/report surfaces.
- **text:** evidence text roles.
- **brand:** gold action/focus token.
- **focus:** visible focus ring.
- **status:** verified/success, warning, critical/error and information roles.

## Non-recolorable domain information

- Preserve verified/invalid/unknown/unsigned driver and signature semantics.
- Preserve critical red, success green and information blue where protocol requires.
- Preserve device identity, hashes, event history and package evidence.
- Preserve read-only and simulation-only action boundaries.
- Keep status meaning paired with text, icon, shape or pattern.
- Treat hue as undefined when OKLab chroma C ≤ 0.0001; do not force neutral colors onto a hue circle.
- Verify actual foreground/background contrast: 4.5:1 normal text and 3:1 large text.
- KCH's weighted score is a context-specific decision aid, not an objective proof of beauty.

## Forge Shells adaptation

CRYO_ATLAS for inventory; VOID_CATHEDRAL only for sourced topology/metrics; OBSIDIAN_MONOLITH for one selected device summary. Domain safety colors are excluded from hue optimization.

Selected archetypes: CRYO_ATLAS, VOID_CATHEDRAL, OBSIDIAN_MONOLITH. The uploaded source marks its Reaper/.ka syntax as reconstructed; it is a design sketch until checked against the reference runtime. Fault/busy/calm states must come from the real domain provider, never from load percentage alone.

Glass budget: Inventory, hashes, signatures and reports stay opaque. At most one translucent non-critical context layer.

## Acceptance checks

Status-to-label/icon parity, read-only semantics, contrast in evidence rows and no fabricated success state.

The JSON profile is the machine-readable adapter contract. Canonical equations and model definitions remain owned by Kaskad; this repository owns its role mapping, local token source and domain-specific regression checks.
