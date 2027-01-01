# Pytyliki — Brand identity v1

**Category:** Native processor-systems workstation  
**Tagline:** Know your machine. Measure with bounds. Trust only evidence.  
**Essence:** Calm precision for local processor inspection and bounded measurement.

## Positioning

Pytyliki is a precision instrument for understanding a local machine. The identity is calm, legible and exact: trustworthy engineering, not a gaming benchmark or a synthetic performance promise.

**Audiences:** systems developers and performance engineers; IT labs and QA teams; native-tool and DSP developers.

**Promise:** turn processor and system facts into bounded, explainable observations.

**Personality:** precise · measured · transparent · technical · quietly confident.

## Wordmark and symbol

The symbol is a **calibration die**: a compact processor frame with four measurement rails converging on a central pulse. It communicates instrumentation and repeatability, never speed certification. The primary lockup pairs the symbol with the exact **Pytyliki** wordmark and the descriptor “Native processor-systems workstation”.

Use the supplied vector lockup on dark or light semantic backgrounds. Keep clear space equal to one inner-frame width. Do not stretch, bevel, glow, recolour individual rails or place the mark over busy screenshots. Use the symbol alone only in compact application chrome; pair it with the descriptor in first-contact materials.

![Pytyliki brand lockup](../assets/identity/brand-lockup.svg)

## Colour system

Gold is the primary action colour. Cyan is reserved for processor telemetry and informational signals. Success, warning, danger and unknown states remain separate from the brand accent.

| Role | Dark | Light |
|---|---|---|
| canvas | `#080B0F` | `#F5F1E8` |
| surface | `#111820` | `#FFFCF5` |
| elevated | `#19242C` | `#FFFFFF` |
| text | `#F4F7FA` | `#202B33` |
| secondary | `#D0D8DE` | `#384952` |
| muted | `#A8B3BC` | `#667780` |
| border | `#32414B` | `#D7D0C1` |
| brand | `#E6B64C` | `#806000` |
| onBrand | `#18212A` | `#FFFFFF` |
| brandSubtle | `#332A16` | `#F3E8C8` |
| accent | `#56C8D5` | `#007B86` |
| success | `#67C49A` | `#276B4A` |
| warning | `#F0B44B` | `#8A5700` |
| danger | `#E47772` | `#A33C39` |
| info | `#77B8DF` | `#146D9C` |
| focus | `#71D6E3` | `#007D8A` |

Colour never carries a status by itself. A value is not tinted cyan unless it is a real measurement; gold does not mean pass/fail.

## Typography and composition

- UI: Inter / Segoe UI / Arial.
- Display: Bahnschrift / Inter / Segoe UI.
- Code and identifiers: Cascadia Code / Consolas.
- Use tabular numerals for timings, counters and capacities. Keep CPU identifiers, commands and register names in monospace.
- Use a 4 px spacing base and a 4, 8, 12, 16, 24, 32, 48, 64 px rhythm. Controls are at least 44 px where the platform allows.
- Establish machine context first, measured output second, evidence and interpretation beside or below the primary result.

## Imagery and diagrams

Use calibration grids, simple processor silhouettes, signal paths, restrained cyan highlights and genuine UI captures. Diagrams label units, scope and data origin. Never fabricate benchmark numbers or imply certification.

## Voice and content rules

State what the application observed, which conditions applied and what remains unknown. Prefer “reported”, “measured in this run”, “candidate” and “not available” over absolute claims. Keep safety boundaries close to the action they constrain.

## Claims that must remain bounded

- A reported ISA flag is not proof every instruction is executable on the current OS state.
- A benchmark is a bounded observation, not a universal ranking.
- Reference contracts do not imply shipped physical hardware control.
- Brand and theme changes must not change measurement, diagnostic or read-only behaviour.

## Source of truth

[Machine-readable brand tokens](brand-system.v1.json) · [Design map](DESIGN_MAP_V1.md) · [Surface-map data](design-map.v1.json) · [Vector map](../assets/identity/design-map.svg) · [CSS tokens](../assets/identity/tokens.css).

The portfolio visual contract remains in [visual-system.v1.json](visual-system.v1.json); this file owns Pytyliki's product palette.