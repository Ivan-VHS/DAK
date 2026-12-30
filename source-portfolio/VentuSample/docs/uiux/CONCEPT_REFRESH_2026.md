# VENTUSAMPLE — visual concept refresh

**Status:** concept art and implementation direction only. The SVG is not evidence that the current application already renders this UI.

## Direction

A composed, premium workspace for **crategraph audio workstation**. Preserve the product's identity and task model. Use a compact navigation rail, clear hierarchy, a dominant work surface and a quiet contextual inspector.

**Accent:** `#F06A66`. It is an identity signal, not a replacement for semantic status or domain-data colours.

## Interface contract

- 8 px spacing rhythm; 12–16 px panel geometry; 44 px preferred touch targets.
- Dense information is grouped into clear sections; primary work remains opaque and readable.
- Context panels collapse responsively without hiding actions or losing state.
- System UI fonts for reading; monospace for code, IDs, measurements and timelines.
- Visible keyboard focus, hover, pressed, selected and disabled states; status never depends on colour alone.
- WCAG AA contrast target for normal text; honor reduced-motion settings.
- Preserve native toolkit, APIs, file formats, data semantics and established accessibility behavior.

## Navigation profile

- Studio
- Generator
- Arrangement
- Mixer
- Sample library
- Master

## Adoption boundary

Build from the current application's source-of-truth UI layer. Do not ship the SVG as a static screenshot background or imply that its sample data is live. Record implementation and visual-regression evidence separately from this concept.
