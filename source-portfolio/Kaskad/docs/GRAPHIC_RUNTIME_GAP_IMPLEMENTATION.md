# Graphic Runtime Gap Implementation — Kaskad

## Scope
Kaskad is a mathematical research corpus and scientific-computing project. Its visual system should express traceability, mathematical structure and evidence—not imitate an operating-system shell or package manager.

## Read-before-write findings
- Canonical identity tokens: `assets/identity/tokens.css`.
- Existing responsive research site: `site/index.html`, `site/styles.css`.
- Existing visual tests: `tests/test_site_visual_system.py`.
- Existing design contract: `docs/visual-system.v1.json`.

## Missing implementation targets
1. Complete the token registry with semantic typography, grid, density, border, motion and state roles while preserving Kaskad's jade/ruin/obsidian identity.
2. Define accessible reusable components for theorem/definition panels, proof status, assumption and limitation callouts, evidence tables, formula blocks, research navigation and citation/source records.
3. Ensure mathematical notation, long formulas and code/evidence blocks reflow or scroll locally without causing page-wide horizontal overflow.
4. Add compact/mobile navigation, safe-area spacing, responsive figure behavior and keyboard-accessible disclosure controls.
5. Bind proof/claim status to canonical research metadata; never use decorative status badges to imply a proof exists.
6. Add visual regression and accessibility checks for theme, focus, contrast, reduced motion and 320–430 px widths.

## Acceptance evidence
- Site tests and static checks pass.
- Research claims and evidence remain data-driven and auditable.
- UI changes do not alter mathematical definitions, proof boundaries or computational results.
