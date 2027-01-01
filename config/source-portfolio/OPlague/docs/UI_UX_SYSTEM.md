# OPlague UI/UX

| Surface | Interaction |
|---|---|
| Inventory | read-only refresh; visible status |
| Package inspector | metadata, hashes, limits; no extraction |
| Metric Lab | JSON profiles; rejects invalid dimensions |
| Compatibility dry-run | exact ID candidates; manual review |
| Reports | scrollable, copyable, explicit export |
| Settings | versioned local theme preference |

Theme: exactly two user-facing appearance modes, MORA Light and MORA Dark. The native startup mode is inherited from `MORA_THEME_MODE`; explicit user selection is retained. Old theme names are normalized internally to one of these modes and are not exposed as selectable choices. Keep tables resizable, data surfaces opaque, keyboard focus visible and status text explicit. Live PnP is Windows-only; saved-file analysis is portable.

## Product profile — Stage 0.5

The normative six-cycle / 666-rule contract is maintained in [UI/UX Codex 40026](UI_UX_PROFILE_STAGE_0_5.md). Light/Dark themes expose brand-compliant Success/Warning/Error/Info text roles and validate all semantic text pairs against 4.5:1 WCAG AA. Inventory and inspection remain read-only by default; no status style implies that a driver has been changed. Keyboard-only and 200% scaling remain release-level manual checks.

## UI/UX 2026 convergence

See [UI_UX_2026_CONVERGENCE.md](UI_UX_2026_CONVERGENCE.md) for shared tokens, accessibility targets, responsive behavior and motion budgets. The read-only product boundary remains authoritative.

## Anatidae desktop visual refinement

The workbench uses the shared 5 px white-blue-red identity band and theme-aware data surfaces. Device inventory rows may use subtle alternating surfaces for scanability, but selected rows and status text must remain readable. The visual layer must not imply installation, modification or certification: inspection stays read-only.


## Shared MORA UI/UX baseline

- Body and control text use a 16 px equivalent baseline; metadata may use 12–14 px and section headings 20–28 px. Oversized button and navigation labels are not a substitute for hierarchy.
- Interactive targets are at least 44 × 44 logical px. Dense visual controls may keep a compact glyph inside this hit area.
- Normal text contrast is at least 4.5:1; large text and non-text focus indicators are at least 3:1 against the composited surface.
- Selection, warning, error, success and information each use semantic tokens. Meaning is also communicated with text/iconography, never color alone.
- The MORA theme toggle operates within Light/Dark only. Product-specific gold, purple or signal colors remain semantic product accents, not additional appearance modes.
- Reduced Motion and opaque fallbacks remain available; essential state changes are never represented by animation alone.
