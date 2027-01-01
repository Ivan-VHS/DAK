# Kaskad visual profile — 1993–2026

**Scope:** mathematical research atlas, theory and definition pages, claim registries, proofs, counterexamples, computational evidence and editorial documentation.

## Design character

Kaskad is a mathematics-first research corpus. Its interface should feel like an archival atlas and a precise laboratory notebook, not a general-purpose SaaS dashboard or military terminal. Preserve the existing Jade / Ruin / Obsidian palette, editorial typography and dark mineral surfaces, with warm paper as a reading surface and restrained antique gold for navigation and provenance.

## Historical synthesis

| Era | Retained visual idea | Current adaptation |
|---|---|---|
| 1993 — scientific workstation | plot frames, coordinate systems, explicit legends, tabular reference data | vector diagrams with exact labels, units and accessible text alternatives |
| 2003 — reference tools | dense indexes, stable section tabs, visible status fields | compact claim/source tables with clear IDs and keyboard navigation |
| 2016 — editorial web | typographic rhythm, long-form hierarchy, responsive grids | fluid reading width, anchored sections and progressive navigation |
| 2026 — evidence-aware research | traceable provenance, accessible status, reduced motion and high-DPI | claim lineage, method/version metadata and explicit epistemic boundaries |

## Semantic status language

| Role | Token / visual cue | Meaning |
|---|---|---|
| defined | jade | formally defined object or completed definition record |
| pending | violet | work not yet completed or status awaiting resolution |
| open | warm ochre | open obligation or unresolved question |
| counterexample | muted lacquer red | negative evidence or a boundary case |
| computational evidence | mineral teal / gold | reproducible finite or numerical observation with declared scope |

Every status is also written as text. Color alone never encodes mathematical meaning.

## Information architecture

The canonical reading route is:

1. Locate the research programme and canonical source.
2. Read definitions, domain and assumptions.
3. Inspect claim identity, type, status and dependencies.
4. Review proof or explicit open obligation.
5. Check counterexamples and computational evidence.
6. Record exact source, version and provenance.

The same distinction applies to diagrams: a dependency graph, finite check, numerical estimate, conjecture and formal proof are separate information types. A finite computation does not become a proof by visual styling.

## Typography and layout

- Use a serif display face for mathematical/editorial identity, sans-serif for navigation and explanation, and monospace for identifiers, formulas in source form, versions and values.
- Keep formulas selectable text or semantic MathML/LaTeX in the source; SVG labels are a complement, never the sole copy of a mathematical statement.
- Use aligned tables and diagrams with explicit legends. Include units, precision, rounding mode and error bounds for numerical estimates where applicable.
- Responsive grids must reflow while retaining labels, dependencies and assumption lists.
- Preserve keyboard focus, forced-colors support, reduced motion and a 44 px target where an element is interactive.

## Material and motion

Use paper, graphite, jade, muted plum and aged gold as controlled materials. Texture is allowed only in decorative backdrops; it never sits beneath formulas or dense proof text. Motion reveals navigation state and context only; no ambient movement is required for the research workflow.

## Integrity constraints

Do not change definitions, axioms, theorem statements, proof bodies, conjecture labels, counterexamples, citations, claim IDs or epistemic status as part of visual work. Do not relabel a computational observation as a proof. All diagrams must say whether they represent a navigation map, a dependency relation, a proof structure or a computational pipeline.
