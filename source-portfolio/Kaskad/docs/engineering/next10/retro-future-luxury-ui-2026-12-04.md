# NEXT-10 — Retro-Future Luxury UI / Kaskad

**Date:** 2026-12-04 · **Branch:** feat/retro-future-luxury-ui-v1

## Known / Inferred / Unknown
- **Known:** Kaskad is a documentation-first mathematical corpus; site/styles.css and site/index.html are the only live web surface; visual system tests exist.
- **Inferred:** an atlas/chrome/navigation refinement can preserve Jade/Obsidian without touching mathematical claims or source documents.
- **Unknown:** screenshot/render verification at all device widths and assistive technologies in a live browser.

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Audit site and scientific design source | AGENTS, HTML/CSS, JSON contract, Jade style and tests inspected | README/docs design differs from site; preserve both owners | High | Verified |
| 2 | Define atlas visual overlay | Jade, violet, gold, plum and epistemic semantics preserved | No generic system-dashboard palette | High | Ready |
| 3 | Extend site semantic tokens | Metal frame, tab, command, focus and responsive density tokens | Existing tests inspect stable jade/gold tokens | High | Ready |
| 4 | Refine editorial header and atlas navigation | S60-like predictable menu and XP-like title structure | Keep mobile menu and anchors functional | Medium | Predicted |
| 5 | Refine formula/evidence surfaces | Quiet cards, clear formulas, proof index and source markers | Decorative density can undermine math | High | Predicted |
| 6 | Add responsive/interaction tests | Existing visual tests plus new token contract assertions | Preserve static/no-JS behavior | High | Predicted |
| 7 | Verify mobile reading and focus | 320 px, 560 px, 820 px and keyboard path | Real browser capture unavailable | Medium | Predicted |
| 8 | Update editorial style guide | JADE_ATLAS_STYLE and visual-system JSON aligned | Never modify scientific material | High | Predicted |
| 9 | Run visual and documentation checks | Kaskad site tests and docs validation | CI may still be pending | Medium | Predicted |
| 10 | Open review PR and refresh NEXT-10 | Report evidence and unresolved QA | No merge before checks | High | Predicted |


## Implementation evidence
- `site/styles.css` adds a Jade/Obsidian-preserving material layer for the header, hero plate, commands, mobile menu and focus treatment.
- The mobile menu summary now retains 44 px dimensions at the narrowest media query; reading surfaces and formulas remain unchanged.
- `tests/test_site_visual_system.py` asserts the new token and geometry contract while preserving Jade/Violet/Gold constants and the mathematical site identity.
- `docs/JADE_ATLAS_STYLE.md` defines the new shell treatment and explicitly bars visual edits from changing mathematical content or proof status.

**Verification boundary:** static CSS/HTML tests are added; actual browser screenshots at target widths and screen-reader review remain release QA.
