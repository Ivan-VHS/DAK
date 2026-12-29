# UTKA Unified UI/UX 2026 — Kaskad Research Workbench

**Product:** Kaskad Research Workbench  
**Purpose:** K3 positional mathematics, formal claims and computational evidence.  
**Status:** canonical design contract and 50-pattern product UX inventory; this file is not proof that every listed surface is implemented.

## 1. Unified direction

Keep Kaskad's Jade/Atlas research identity and editorial reading profile. The shared shell, spacing, navigation and accessibility are unified; mathematical status and notation remain domain-specific.

All products share one interaction grammar: task-first hierarchy, visible state, predictable navigation, honest progress, progressive disclosure, reusable components, keyboard access, high-DPI behavior and restrained motion. The common language is modern technical editorial design: precise grids, quiet surfaces, sharp typographic hierarchy, fine borders, purposeful density and one focused accent rather than decorative noise.

The shared system does not force the same screen layout onto every product. An editor remains an editor, an evidence inspector remains read-only, a mathematical reader remains editorial, an audio workstation remains a production surface, and KUNGEN remains a learning system.

## 2. Consolidated source documents

- docs/EDITORIAL_SHELL_UX_STANDARD_V1.md
- docs/JADE_ATLAS_STYLE.md
- docs/SITE_UI_ARCHITECTURE.md
- docs/TECHNICAL_ATLAS_UI.md
- docs/UI_UX_REMEDIATION.md
- design-system/IVHS_COLOR_SYSTEM_V1.md
- design-system/TYPOGRAPHY_SYSTEM_V1.md

When documents disagree, preserve product semantics, safety/privacy boundaries and actual implementation evidence first; then apply the common interaction/accessibility contract; then the repository's canonical semantic tokens; then product-owned visual identity; and only then optional decorative profiles. Older visual systems are retained as adapters or references, not as competing button, navigation, spacing, focus or motion standards.

## 3. Shared visual foundation

- **Palette:** use the repository's canonical semantic token source. UTKA technical shells use IVHS Triad 22 black/white/yellow; explicitly owned identities such as Kaskad and KUNGEN retain their own brand accents.
- **Typography:** follow UTS-30 where adopted. Inter for interface; IBM Plex Sans for technical hierarchy; JetBrains Mono / IBM Plex Mono for code, IDs and measurements; Literata/PT Serif for sustained research reading. Decorative faces are restricted to short identity artwork.
- **Geometry:** 4 px base scale; preferred steps 4, 8, 12, 16, 24, 32 and 48 px; 8 px is the common layout rhythm.
- **Targets:** 40–44 logical px for frequent desktop actions; 44 px minimum where practical for touch and 48 dp for touch-first surfaces.
- **Surfaces:** stable opaque panels for code, logs, measurements, formulas, waveforms, evidence and tables. Translucency is optional shell chrome only, with an opaque fallback.
- **Composition:** one primary task surface, one contextual inspector and secondary navigation/tools that can collapse.

Semantic roles are named: `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `onBrand`, `focus`, `selection`, `success`, `warning`, `error` and `info`. Status always has text/icon/shape alongside colour; yellow is a focused action signal, not long-form body text; text on yellow is dark ink.

## 4. Shared interaction grammar

- Persistent context: product identity, current workspace/object, scoped search or command entry and genuine session state.
- Primary work surface owns the largest area; contextual inspector shows selected-object facts, provenance, units, status and help.
- Contextual action rows keep a small set of labeled actions next to the object they affect.
- Filters show scope and selected state; queries survive navigation.
- Dialogs explain consequences, provide primary/cancel actions, safe Escape handling and focus restoration.
- Feedback acknowledges local actions immediately and announces completion only after the operation completes.
- Empty, loading, stale, partial, failed and successful states are distinct; never simulate telemetry, progress or backend state.
- Destructive actions state scope/consequence and provide undo/recovery where the data model supports it.

## 5. Accessibility, motion and performance

- Meet WCAG 2.2 AA: 4.5:1 normal text and 3:1 large text and essential non-text control boundaries; aim higher for sustained reading.
- Full keyboard operation, visible focus distinct from hover/selection, meaningful accessible names, label/control associations and logical focus restoration are mandatory.
- Test 100%, 125%, 150% and 200% scaling, narrow layouts, localization expansion and keyboard-only operation.
- Respect high contrast, text scaling and OS reduced-motion preferences. Colour, motion and hover are never the only state cue.
- Motion budgets: acknowledgement 0–40 ms; hover/focus 80–140 ms; pane transition 160–240 ms; context transition 260–380 ms. Reduced Motion removes spatial movement and caps retained fades at 80 ms.
- Eco mode suppresses nonessential refresh, particles, blur and ambient effects. No perpetual animation, flashing or decorative parallax in precision workflows.
- Presentation code never enters DSP, benchmark, hardware inspection, kernel, compiler, queue-policy, proof-validation or other domain-critical worker paths.
- Never recolour measurements, waveforms, syntax meaning, mathematical proof status or security severity as brand decoration.

## 6. Product UX inventory — exactly 50 patterns

This is the product-specific design backlog and acceptance map. Each item is a UX contract to implement or verify against the real product; it does not assert current runtime availability.

### 1. Research navigation and reading

01. **Research home.** Present research map, active questions and canonical links without ranking conjectures as results.
02. **Topic navigation.** Organize foundations, K3 system, claims, counterexamples, computation and publications.
03. **Document reader.** Use an editorial column with stable anchors, readable line length and citation access.
04. **Reading progress.** Persist local reading position only when enabled; never imply cloud synchronization.
05. **Glossary panel.** Show canonical terms, definitions and cross-references with source links.

### 2. Notation and computation

06. **Notation reference.** Provide searchable symbols, conventions and valid K3 forms.
07. **Formula display.** Render formulas accessibly with selectable source and readable fallback.
08. **Equation copy.** Copy exact source notation and identify whether source or formatted output is copied.
09. **K3 positional converter.** Accept finite inputs and show parse, normalization and result separately.
10. **Base-1000 place view.** Display grouped positions with explicit place labels and zero-padding rules.

### 3. Finite operations

11. **Finite arithmetic workbench.** Expose supported exact operations and preserve actual domain bounds.
12. **Input parser diagnostics.** Point to malformed symbols/positions with precise explanations.
13. **Operation trace.** Show computational steps and assumptions without implying proof of a general claim.
14. **Comparison view.** Align two values/expressions and mark exact differing positions.
15. **Radix/format settings.** Expose supported notation options and explain representation effects.

### 4. Claims, proofs and boundaries

16. **Claim registry.** List claims with stable IDs, statement, scope and lifecycle status.
17. **Claim detail page.** Separate statement, assumptions, proof obligations, evidence and review history.
18. **Proof obligation tracker.** Show unresolved obligations and dependencies without auto-promoting status.
19. **Proof document editor.** Keep source, mathematical rendering and review comments synchronized.
20. **Derivation view.** Present steps with references to definitions and assumptions.

### 5. Counterexamples and review

21. **Counterexample catalogue.** Show exact input/output, scope and reproducibility details.
22. **Hypothesis board.** Mark conjectures as open and separate them from proved theorems.
23. **Independent review panel.** Attach reviewer, scope, date and evidence to a specific claim version.
24. **Proof status legend.** Distinguish definition, assumption, proved theorem, conjecture and finite computation.
25. **Review history.** Show review changes and previous decisions without overwriting provenance.

### 6. Experiments and evidence

26. **Finite experiment builder.** Define bounded inputs, operation and limits before computation.
27. **Experiment execution log.** Record implementation version, parameters, environment and result.
28. **Reproducibility receipt.** Provide exact command/configuration and source revision.
29. **Native/Python comparison.** Display separate implementation results and report parity only when tested.
30. **Evidence provenance panel.** Trace every chart/result/assertion to a file, experiment or review.

### 7. Publishing and citations

31. **Citation manager.** Preserve author, source URL, title and access date.
32. **Bibliography view.** Filter and export references without changing canonical citations.
33. **Technical atlas.** Map systems, definitions, tools and linked evidence.
34. **Diagram viewer.** Offer zoom, pan, textual description and source-data links.
35. **Publication preview.** Check headings, formulas, citations and link integrity before publishing.

### 8. Search and workspace

36. **Graph/table comparison.** Expose exact values in tables alongside plots for accessible verification.
37. **Corpus search.** Search indexed canonical docs and display indexed scope.
38. **Search filters.** Filter by topic, claim type, status and date while preserving query.
39. **Document version diff.** Show exact textual and mathematical changes between revisions.
40. **Static-site navigation.** Keep URL, active section and breadcrumb aligned with the current article.

### 9. Accessibility and typography

41. **Workbench split view.** Inspect source and rendered article/evidence together where supported.
42. **Local workspace.** Keep experiments/preferences separate from canonical research records.
43. **Export package.** Preview selected documents and formats before export.
44. **Reading theme.** Offer light/dark/paper surfaces while preserving Jade research accents.
45. **Typography roles.** Use Literata/PT Serif for reading and JetBrains/IBM Plex Mono for identifiers.

### 10. Research trust

46. **Keyboard navigation.** Provide heading, link, search and formula navigation without pointer dependency.
47. **Reduced motion/contrast.** Respect system settings and preserve meaning in static states.
48. **Math accessibility.** Provide descriptions or source fallback for important equations and diagrams.
49. **Uncertainty disclosure.** Show missing evidence, open assumptions and unreviewed claims in context.
50. **Research boundary notice.** State that finite computation, passing tests and draft proofs are not interchangeable.

## 7. Architecture and capability truth

The shared design system owns presentation tokens, layout, navigation, interaction states, accessibility and motion. Product code owns domain state, validation, execution, data provenance, permissions and persistence. Theme changes never alter application behavior or protocol meaning.

If a feature needs a native compositor, device provider, background service, remote API, audio engine, compiler, privileged broker or another unavailable dependency, the UI must label that maturity boundary. Use explicit labels such as **Implemented**, **UI preview**, **Backend**, **Policy only**, **Native gate**, **Planned** and **Unsupported**; update them only with evidence.

## 8. Definition of Done

A UI/UX change is ready only when it uses semantic tokens and shared geometry; defines normal, hover, pressed, selected, disabled, focus, error and warning states; passes keyboard and accessible-name review; meets contrast targets in supported themes; survives 200% scaling, narrow layout and localization; honors Reduced Motion and Eco; represents empty/loading/partial/stale/failure states truthfully; preserves domain behavior and permissions; and records automated tests separately from manual platform checks.

A design document alone does not mark a feature complete.

## 9. Maintenance

This file is the repository's single entry point for the 2026 unified UI/UX contract and its 50-pattern product inventory. Preserve linked source documents for detailed requirements and historical traceability. Do not add another competing palette or component canon without updating the shared source and validating affected adapters.
