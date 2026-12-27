# Kaskad — Mora workbench integration

**Status:** specified, not activated  
**Surface:** local research-atlas panel  
**Contract:** [workbench.v1.json](workbench.v1.json)

Mora is the desktop entry point for Kaskad's research corpus. The Kaskad panel is a navigation and reading surface for research programmes, canonical definitions, claim records, dependency graphs, proof references, counterexamples and computational evidence.

## Ownership and integrity

Kaskad remains the source of truth. Mora must open canonical Kaskad records and retain their identifiers, assumptions, dependencies, source revision and evidence class. The panel is read-only: it must not edit axioms, definitions, theorem statements, proof bodies, citations, claim IDs or epistemic status.

A finite computation, numerical estimate or passing test is not a mathematical proof. The panel must preserve the distinctions already defined by Kaskad's scientific documentation standard.

## Shell contract

- Use the shared `MORA_THEME_MODE` semantic theme boundary; do not bundle a competing palette or fetch remote theme assets.
- Reflow the research atlas for desktop, tablet and mobile without losing labels, formulas, assumptions or provenance.
- Preserve keyboard navigation, visible focus, reduced-motion behavior and readable selectable mathematical text.
- Keep the panel local-only. It does not fetch source documents from the network or execute project commands.
- No executable entry point is declared. The current registration is a panel contract, not a native launcher.

## Canonical project routes

- [Kaskad README](../../README.md)
- [Documentation index](../../docs/INDEX.md)
- [Scientific and mathematical documentation standard](../../docs/SCIENTIFIC_MATHEMATICAL_DOCUMENTATION_STANDARD.md)
- [Claim registry](../../docs/K3_CLAIM_REGISTRY.json)
- [Visual profile](../../docs/VISUAL_PROFILE_1993_2026.md)

A future Mora renderer may add search and filtered navigation, but any write workflow requires a separate Kaskad-owned API contract and explicit review.
## Visual reference

The future panel follows the warm boutique/editorial target: linen and ivory reading surfaces; espresso, cocoa and taupe structure; sand and champagne materials; restrained burgundy and clay accents; soft diffuse lighting, matte finishes and low visual noise. Keep formulas, identifiers and evidence tables crisp and selectable. This is a design target, not a claim that a rendered panel has passed contrast or accessibility validation.

## Mora window profile

See [window-profile.v1.json](window-profile.v1.json). Kaskad is an embedded, read-only research-atlas panel rather than a separate desktop window. The main surface preserves selectable formulas, definitions and proof references; the context area retains assumptions, dependencies, source revision and evidence class. No floating glass panel may obscure mathematical text, and no shell action may edit axioms, proofs, claims or evidence status. The profile remains **specified, not activated**.
