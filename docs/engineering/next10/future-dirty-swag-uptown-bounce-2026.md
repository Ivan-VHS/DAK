# NEXT-10 — DAK desktop + DAK ANTHEM visual profile 2026

## Outcome
Unify visual quality through MORA without collapsing the fixed desktop Imperial Noir shell and the separate DAK ANTHEM mobile command surface.

## Ten stages
1. Audit desktop shell, ecosystem MORA CSS, mobile-dak preview, Anthem tokens and relevant tests; gate: desktop/mobile ownership mapped.
2. Map desktop black/white/gold roles; gate: fixed palette and app glyph identity preserved.
3. Refine desktop taskbar/dock, window chrome, navigation, launcher and status; gate: focus and active window remain clear.
4. Connect mobile/anthem.tokens.css to the mobile preview; gate: no desktop import.
5. Apply S60 Back, command bar, list focus, route restoration and context menu; gate: keyboard/touch equivalents.
6. Check safe areas, 44 px targets, responsive app grid and dynamic type; gate: 320 px width and text scaling.
7. Distinguish simulated from actual system data; gate: no fake battery/network/CPU claims.
8. Check Reduced Motion, high contrast, visible focus and blur fallback; gate: no essential motion dependency.
9. Run npm test and fresh desktop/mobile captures; gate: exact command/results recorded.
10. Update design system and Figma register only with verified references; gate: reviewable branch, no unapproved merge.

## Known / Inferred / Unknown
- Known: desktop and mobile visual profiles are separate; DAK ANTHEM has its own tokens and S60-derived UX contract.
- Inferred: mobile preview can reuse those tokens if stylesheet mapping is explicit.
- Unknown: full host compositor/OS integration and real mobile hardware behavior.

## Boundaries
Do not import Anthem styles into desktop or change kernel, boot, compositor or hardware behavior as part of a graphic pass.
