# Pytyliki visual profile — 1993–2026

**Scope:** Pytyliki workstation, documentation, architecture maps and product illustrations. The native C11 core and its local, bounded diagnostic workflows remain the source of product truth.

## Visual direction

Pytyliki is a measurement workstation, not a consumer dashboard. Its modern visual language combines 1993 instrument geometry (calibration rails, clear measurement zones and instrument labels), 2003 workstation density (compact tabs, tactile actions and visible status), 2016 responsive composition (reflowing panels and hierarchy), and 2026 evidence-aware accessibility.

- **Canvas:** silicon graphite and deep slate; use opaque surfaces for tables and measurements.
- **Primary identity:** warm measurement amber for user attention and action.
- **Technical context:** cool blue for navigation, connection and focus; do not confuse blue with a success state.
- **Status:** green for validated results, amber for attention or unknown, red for errors; always include text and shape.
- **Type:** UI sans for instructions; tabular monospace for clocks, identifiers, units, benchmark values and logs.
- **Layout:** instrument header, explicit module navigation, bounded operation setup, result/evidence area and local session log. Reflow panels instead of scaling dense desktop content down.
- **Materials:** brushed-metal edges and fine coordinate grids are low-contrast framing only. Never put texture under data or code.
- **Motion:** short acknowledgement and selected-state feedback only. Reduced motion and low-power preferences suppress nonessential transitions.

## Product-truth rules

- CPU identity, topology and reported ISA are host observations; capability reporting is not proof that an instruction was executed.
- Benchmarks are bounded workloads with repeat counts, warm-up separation, checksums and integrity flags; charts must use measured result objects and explicit units.
- Source inspection and QCS diagnostics are not source execution or rewriting.
- DSP views are offline and local. A waveform or meter must bind to an actual preview/render buffer.
- TRACE history must preserve run identity, ordering and measurement compatibility. Empty, stale, invalid and unavailable data are distinct states.
- Never put fabricated machine metrics in screenshots. Concept art may show placeholders only when visibly labelled as illustrative.

## Asset map

- `assets/pytyliki-hero.svg` — brand hero illustration.
- `assets/pytyliki-workstation-preview.svg` — illustrative desktop layout; all sample values are labelled as placeholders.
- `assets/readme/dashboard.svg` — high-level workflow map, not a screenshot.
- `assets/screenshots/pytyliki-workstation.png` — retained real application capture; refresh only from a freshly built workstation.

## Era synthesis

| Era | Contribution | Modern adaptation |
|---|---|---|
| 1993 | Instrument panels and explicit measurement geometry | Grid, calibrated rails, labelled units and bounded chart regions |
| 2003 | Dense workstation navigation and direct control | Compact module tabs and tactile buttons with accessible target sizes |
| 2016 | Responsive layout and typographic hierarchy | Reflowing work areas and progressive disclosure |
| 2026 | Evidence provenance and accessibility | Unknown/stale/error states, high-DPI, reduced motion, keyboard and touch parity |

This profile follows the cross-repository contract in [Reaper — Infernal Visual System](https://github.com/Ivan-VHS/Reaper/blob/main/docs/INFERNAL_VISUAL_SYSTEM.md) without replacing Pytyliki's product identity.
