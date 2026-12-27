# UTKA Unified UI/UX 2026 — OPlague Workbench

**Product:** OPlague Workbench  
**Purpose:** Read-only hardware inventory and driver-package analysis.  
**Status:** canonical design contract and 50-pattern product UX inventory; this file is not proof that every listed surface is implemented.

## 1. Unified direction

Use the unified dark/light shell with yellow for primary navigation and focus; device state, signature outcome and security severity remain explicit and semantically distinct. The product remains read-only.

All products share one interaction grammar: task-first hierarchy, visible state, predictable navigation, honest progress, progressive disclosure, reusable components, keyboard access, high-DPI behavior and restrained motion. The common language is modern technical editorial design: precise grids, quiet surfaces, sharp typographic hierarchy, fine borders, purposeful density and one focused accent rather than decorative noise.

The shared system does not force the same screen layout onto every product. An editor remains an editor, an evidence inspector remains read-only, a mathematical reader remains editorial, an audio workstation remains a production surface, and KUNGEN remains a learning system.

## 2. Consolidated source documents

- docs/UI_UX_SYSTEM.md
- docs/UI_UX_2026_CONVERGENCE.md
- docs/UI_UX_CODEX_40026.md
- docs/INFERNAL_VISUAL_SYSTEM.md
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

### 1. Device inventory

01. **Inventory overview.** Summarize devices and collection scope using the real PnP provider timestamp.
02. **Device table.** Show name, class, manufacturer and state in a resizable keyboard-navigable table.
03. **Device detail drawer.** Expose IDs/provider fields and provenance without implying modification.
04. **Hardware ID inspector.** Display exact hardware/compatible IDs with copy and normalized comparison.
05. **Device status legend.** Pair status text with icon/shape; never infer certification from color.

### 2. Collection and package input

06. **Inventory refresh.** Show refresh start/source/completion only after provider returns.
07. **Inventory filters.** Filter by class, manufacturer, state and ID while preserving context.
08. **Device search.** Search captured inventory and highlight exact field matches.
09. **Unknown-device view.** Explain missing metadata and show raw identifiers without guessing a driver.
10. **Collection capability panel.** Separate Windows live inventory from portable saved-file inspection.

### 3. Package inspection

11. **Package import.** Accept documented package inputs and show size/extension limits.
12. **INF inspector.** Parse bounded INF content with source line context.
13. **ZIP package browser.** List bounded archive entries without extracting files.
14. **UDRV package inspector.** Validate supported UDRV structure and show rejected fields/bounds.
15. **Package manifest view.** Show manifest identity, version, declared files and parser findings.

### 4. Evidence and compatibility

16. **Hash panel.** Show algorithm, digest, input identity and completion state.
17. **Signature metadata view.** Display available Authenticode signer/timestamp metadata without overstating trust.
18. **Inspection plan builder.** Compose supported read-only checks into a visible ordered plan.
19. **Plan validation.** Reject unsupported inputs and invalid dimensions before execution.
20. **Dry-run review.** Preview exact checks and inputs; provide no install/load/write action.

### 5. Manual review

21. **Hardware ID normalization.** Show original/normalized IDs side by side with transformation notes.
22. **Compatibility candidate table.** Display exact evidence and confidence explanation without auto-selecting a driver.
23. **Candidate comparison.** Compare metadata, source and signature evidence for manual review.
24. **Manual review queue.** Mark findings reviewed without changing device state.
25. **Evidence timeline.** Order inventory, parsing and comparison events with timestamps/source.

### 6. Reports and exports

26. **Finding details.** Show rule, input, evidence, severity and interpretation boundary.
27. **JSON evidence export.** Preview schema and destination before export.
28. **Report composition.** Include selected devices, package findings and provenance.
29. **Copy evidence bundle.** Copy exact IDs, hashes or findings with readable labels.
30. **Report search.** Search by device, ID, hash and diagnostic code.

### 7. History and state

31. **History browser.** Compare saved inspection records without implying live state.
32. **Read-only banner.** Keep non-modifying analysis boundary visible near package workflows.
33. **Blocked action explanation.** Explain why OPlague does not install, load or modify drivers.
34. **Data freshness badge.** Show collection time and whether view is live, saved or stale.
35. **Error taxonomy.** Separate unsupported format, parser limit, provider failure and invalid input.

### 8. Preferences and accessibility

36. **Settings/theme.** Persist local presentation preferences only; theme never affects inspection.
37. **Keyboard navigation.** Support table, tree, dialog and report navigation.
38. **High-DPI layout.** Keep rows, focus indicators and inspector fields usable at 200%.
39. **Accessible status.** Announce refresh, parse and export states through text and accessible names.
40. **Reduced motion/Eco.** Remove nonessential transitions and keep analysis outside UI animation.

### 9. Trust and quality

41. **Privacy disclosure.** State which device metadata/paths enter a report before export.
42. **Redaction preview.** Preview selected field removal before saving or sharing.
43. **Partial-result state.** Show completed and skipped checks separately when a source fails.
44. **No-result state.** Explain searched scope and offer one reset action.
45. **Report integrity view.** Show schema version, hashes and evidence count where available.

### 10. Provenance and handoff

46. **Source attribution.** Trace fields to provider, package entry or parser observation.
47. **Release status.** Show app version and supported input formats without inventing signatures.
48. **Review handoff.** Create a read-only evidence summary for manual driver review.
49. **Operation receipt.** Record input identity, parser version and timestamp for each inspection.
50. **Capability maturity.** Distinguish live provider, offline parser, UI preview and unsupported action.

## 7. Architecture and capability truth

The shared design system owns presentation tokens, layout, navigation, interaction states, accessibility and motion. Product code owns domain state, validation, execution, data provenance, permissions and persistence. Theme changes never alter application behavior or protocol meaning.

If a feature needs a native compositor, device provider, background service, remote API, audio engine, compiler, privileged broker or another unavailable dependency, the UI must label that maturity boundary. Use explicit labels such as **Implemented**, **UI preview**, **Backend**, **Policy only**, **Native gate**, **Planned** and **Unsupported**; update them only with evidence.

## 8. Definition of Done

A UI/UX change is ready only when it uses semantic tokens and shared geometry; defines normal, hover, pressed, selected, disabled, focus, error and warning states; passes keyboard and accessible-name review; meets contrast targets in supported themes; survives 200% scaling, narrow layout and localization; honors Reduced Motion and Eco; represents empty/loading/partial/stale/failure states truthfully; preserves domain behavior and permissions; and records automated tests separately from manual platform checks.

A design document alone does not mark a feature complete.

## 9. Maintenance

This file is the repository's single entry point for the 2026 unified UI/UX contract and its 50-pattern product inventory. Preserve linked source documents for detailed requirements and historical traceability. Do not add another competing palette or component canon without updating the shared source and validating affected adapters.
