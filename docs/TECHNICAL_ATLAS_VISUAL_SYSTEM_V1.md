# Ivan-VHS Technical Atlas — Visual System v1

**Status:** shared product-interface standard  
**Applies to:** desktop applications, workbenches, editors, system shells, research sites and their README documentation  
**Visual source:** the supplied «БАНК» megastructure drawing — an architectural section with numbered levels, technical callouts, transport loops, service bands and a restrained ink-on-paper palette.

## 1. Design intent

The Technical Atlas language treats every application as an inspectable instrument rather than a decorative dashboard. The interface should feel like a well-produced engineering plate: clear hierarchy, measured geometry, concise labels, thin rules, stable surfaces, annotated relationships and data that can be traced back to its source.

The drawing contributes a **visual grammar**, not an application domain. Its layered construction becomes a way to organize panels and workflows; callout lines become a way to explain relationships; the section view becomes a way to expose system structure. Cryogenic, biological or population-management terminology must not be inserted into unrelated products.

The shared rule is: **make structure visible, make state legible, and make every interaction explainable.**

## 2. Foundational principles

1. **Hierarchy before ornament.** Each screen has one dominant work area, a clear navigation rail, a compact context header and optional supporting inspector. Do not make every panel equally prominent.
2. **Layered, not cluttered.** Represent complex systems through named levels, grouped sections, numbered stages and progressive disclosure. Do not turn every item into a card.
3. **Technical annotation.** Use short uppercase section labels, identifiers, leader lines, subtle separators and compact metadata to clarify relationships.
4. **Opaque working surfaces.** Editors, tables, logs, waveforms and diagnostic output need stable backgrounds. Do not simulate frosted glass, blur or transparency behind dense information.
5. **Evidence over spectacle.** Values, units, status, provenance and limits take precedence over animated counters, oversized decoration or unqualified health indicators.
6. **Product-native behavior.** A common visual system must not alter language semantics, DSP output, hardware access policy, device safety boundaries or persistence behavior.

## 3. Color system

The system provides paired paper-light and deep-ocean-dark palettes. Product accents may vary inside the accent role, but the structural colors and semantic status meanings remain stable.

| Role | Light | Dark | Use |
|---|---|---|---|
| Canvas | `#F1F5F7` | `#081B29` | Main application background |
| Surface | `#FFFFFF` | `#102B3D` | Editors, tables and primary panels |
| Elevated surface | `#E4EDF1` | `#17384B` | Selected rows, secondary panels |
| Primary ink | `#122D3C` | `#EDF4F7` | Body text and important values |
| Secondary ink | `#365666` | `#C6D5DE` | Supporting labels |
| Muted ink | `#526F7D` | `#A1B6C1` | Metadata; must remain readable |
| Blueprint accent | `#286783` | `#7EB9D1` | Primary actions, links and active navigation |
| Accent hover | `#1F536A` | `#9ACBE0` | Hover/focus feedback |
| Border | `#BFCDD3` | `#3F6172` | Panel, table and field boundaries |
| Focus | `#875B24` | `#F0C27B` | Keyboard focus ring |
| Caution | `#835100` | `#F0C27B` | Warnings and attention-needed states |
| Success | `#1F704D` | `#8AC9A8` | Confirmed successful operation |
| Error | `#A23737` | `#FF938E` | Failed or blocked operation |
| Information | `#2E6885` | `#8CBEDC` | Neutral informational state |

Do not use the accent color as a universal status color. Success, warning, error and information must remain distinct. Every status includes text or an accessible name; color alone never conveys state. Normal text pairs target WCAG AA 4.5:1 contrast, while non-text focus and control boundaries target at least 3:1.

## 4. Geometry, grid and spacing

- Use a 4 px base unit and the spacing sequence **4 / 8 / 12 / 16 / 24 / 32 / 48 / 64 px**.
- Desktop workspaces use a 12-column content grid with 24 px outer gutters. Tablet layouts use 16 px gutters; narrow layouts use 8–12 px gutters.
- Keep the navigation rail between 208 and 248 px when a persistent rail is useful. The context header is normally 52–64 px high.
- Prefer 1 px separators and 2 px focus outlines. Keep control corners between 2 and 6 px; use larger radii only when the platform convention requires them.
- Align labels, values, table columns, chart axes and annotation leaders to the same grid.
- Support 100%, 125%, 150% and 200% text/display scaling without clipping or hiding critical controls.

## 5. Typography and notation

- **UI text:** system UI sans-serif (Segoe UI, Inter, Noto Sans or a platform-native equivalent).
- **Technical labels and identifiers:** a legible monospace family (Cascadia Mono, IBM Plex Mono, Consolas or platform fallback).
- **Numeric telemetry:** tabular numerals; preserve units and precision.
- Use compact uppercase labels for section identifiers, not for long body copy. Keep body text sentence case.
- Code editors retain syntax-specific typography and readable line-height; do not sacrifice source readability for branding.
- Reserve display-size headings for a single page title. Avoid oversized hero typography inside operational workspaces.

## 6. Core layout patterns

### Workbench
A compact top context band, persistent left navigation, a dominant working canvas and a right inspector when the task benefits from it. The inspector may collapse; the working canvas must retain its identity when resized.

### System map
A central diagram or topology view with numbered nodes, short callouts and a compact legend. Relationships must be understandable without relying on color. Use leader lines sparingly and avoid crossing labels.

### Evidence table
A readable, resizable table with explicit column names, units, provenance, deterministic row selection and bounded scrolling. Keep raw output selectable and copyable.

### Editor
The editor is the primary surface. Output, diagnostics, variables and call stack are supporting panes. Preserve keyboard shortcuts, selection, caret, line numbers and long-line behavior.

### Creation studio
Controls follow the user’s actual workflow. Group them into numbered stages only when the stage order is real. Keep unit labels beside numeric values, show output destination before creating a file, and report progress truthfully.

### Research atlas
Use document identifiers, definitions, dependencies, evidence status and source references as navigation elements. Diagrams are maps, not proof.

## 7. Components and state

- **Navigation:** active items use an accent rule plus a background or weight change. Keep labels visible; icons are supplementary.
- **Buttons:** one clear primary action per task region. Secondary actions use an outline or neutral surface. Destructive actions are visibly distinct and require the product’s existing safety contract.
- **Inputs:** visible labels, explicit units, helpful constraints, keyboard focus and disabled-state contrast.
- **Tabs:** communicate which work area is active; do not make unrelated commands look like tabs.
- **Cards and panels:** use only for real grouping. Prefer aligned sections and tables over a wall of floating rounded cards.
- **Status:** combine a concise word label with a semantic marker. Unknown/unavailable is not success, zero or failure.
- **Charts:** include units, meaningful axes, accessible descriptions and a textual summary for essential trends.
- **Logs and code:** opaque background, selectable text, monospace type and predictable scroll behavior.
- **Empty/loading/error states:** explain what is missing, what is happening, what failed and what the user can do next.

## 8. Motion and feedback

Motion is functional, short and interruptible. Use 100–160 ms for focus/hover feedback and 160–220 ms for panel transitions. Do not animate telemetry values continuously, pulse every status indicator, or use parallax as a substitute for hierarchy. Reduced-motion preferences disable nonessential transitions. Motion must never delay a result, hide a state change or alter application behavior.

## 9. Accessibility and verification

Every application adapter must verify:
- keyboard-only navigation and visible focus across every main workflow;
- semantic status text and sufficient contrast in every supported palette;
- 40–44 px minimum target sizing where practical, with compact exceptions only for dense professional controls;
- 200% scaling, high-DPI display and narrow-window reflow;
- screen-reader names for controls, fields, charts and status;
- reduced-motion behavior;
- long data, empty states, failure states and unavailable hardware/services;
- no visual status that claims an operation succeeded when it was only requested, simulated or unavailable.

Automated contrast tests are necessary but do not replace manual walkthroughs.

## 10. Product adapters

| Product | Primary surface | Adapter emphasis |
|---|---|---|
| Pytyliki | Processor workstation | Hardware identity, benchmark provenance, numerical precision and read-only boundaries |
| Reaper | Language Studio | Editor-first hierarchy, diagnostics, runtime output and debugger context |
| OPlague | Device-evidence workbench | Inventory, package metadata, provenance, candidate matches and explicit read-only state |
| VentuSample | Audio creation studio | Generator-first sequence, units, repeatable seeds, progress and offline export |
| DAK / Mora | Desktop shell | Application catalogue, session context, system navigation and host-managed windows |
| Kaskad | Mathematical research atlas | Definitions, claim status, dependency graphs, proof boundaries and source traceability |

Adapters may use a product-specific accent, but must preserve the shared geometry, typography, surfaces, semantic states and accessibility rules.

## 11. README and screenshot policy

- A screenshot is a capture of a running, built application. Never label an SVG concept plate, mock-up, rendered illustration or static HTML diagram as a runtime screenshot.
- Capture the main application at a useful desktop resolution, with no dialogs obscuring the primary workflow. Include a second view only when it demonstrates a genuinely different task.
- Store captures under `assets/screenshots/` or the repository’s established README image directory. Use descriptive alt text and state the platform/build context in the caption.
- When a GUI changes, refresh the screenshot from the same revision that contains the UI change. CI may publish the capture as an artifact; it must be reviewed before committing it to the README.
- Keep architecture diagrams, design plates and screenshots in separate sections with explicit labels.

## 12. Change discipline

This is a presentation contract. Changes must preserve existing actions, persistence formats, keyboard shortcuts, runtime semantics, device permissions, file safety policies, sample determinism and hardware boundaries. Where a visual change would require a behavioral change, split the work and verify the behavioral contract independently.

**Acceptance:** a new screen is recognizable as part of the Ivan-VHS Technical Atlas system, its product-specific work remains dominant, all essential states are understandable without color alone, and the application behaves exactly as before.
