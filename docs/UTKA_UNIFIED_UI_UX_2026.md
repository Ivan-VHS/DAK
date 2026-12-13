# UTKA Unified UI/UX 2026 — Duck OS / Mora

**Product:** Duck OS / Mora  
**Purpose:** Native operating-system foundation and desktop shell.  
**Status:** canonical design contract and 50-pattern product UX inventory; this file is not proof that every listed surface is implemented.

## 1. Unified direction

Duck OS uses the UTKA black/white/solar-yellow shell. Mora is the desktop product surface; the repository remains DAK, while the operating system is named Duck. Keep system actions honest about native compositor, service and device-provider maturity.

All products share one interaction grammar: task-first hierarchy, visible state, predictable navigation, honest progress, progressive disclosure, reusable components, keyboard access, high-DPI behavior and restrained motion. The common language is modern technical editorial design: precise grids, quiet surfaces, sharp typographic hierarchy, fine borders, purposeful density and one focused accent rather than decorative noise.

The shared system does not force the same screen layout onto every product. An editor remains an editor, an evidence inspector remains read-only, a mathematical reader remains editorial, an audio workstation remains a production surface, and KUNGEN remains a learning system.

## 2. Consolidated source documents

- docs/DAK_SHELL_UX_STANDARD_V1.md (55 shell interaction requirements)
- docs/DAK_MORA_SHELL_CONSOLIDATED_V1.md
- docs/MORA_AMBER_DESIGN_SYSTEM.md (optional material profile)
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

### 1. Shell identity and navigation

01. **Mora home canvas.** A quiet desktop overview with stable launch, workspace and status zones; keep wallpaper separate from actionable controls.
02. **Application launcher.** Search-first launcher with categories, recent items and keyboard navigation; list only installed or known apps.
03. **Global command palette.** One entry point for app commands and shell actions; show scope, shortcut and capability boundary.
04. **Dock and task shelf.** Pin, launch and switch apps; distinguish pinned, running and attention-needed states.
05. **Workspace switcher.** Name and switch workspaces; label native window isolation as gated until compositor support exists.

### 2. Windows and display

06. **Window overview.** Show shell windows and owners; label preview-only surfaces honestly.
07. **Snap-zone preview.** Preview valid zones before commit; native geometry changes require compositor transactions.
08. **Window grouping.** Group related windows with visible membership and an easy ungroup action.
09. **Hide-to-shelf.** Move a window into a recoverable shelf state; distinguish shell hiding from native minimization.
10. **Multi-monitor layout.** Display detected monitors, geometry and scale; distinguish stored preference from applied state.

### 3. Files, search and packages

11. **File manager home.** Show drives, pinned locations and recent files from the real provider.
12. **Directory browser.** Use stable tree/list views, sortable columns and path breadcrumbs.
13. **Quick Look preview.** Preview supported types without executing them; explain missing handlers.
14. **Copy/move queue.** Display source, destination, progress and conflict state with transaction-backed cancel.
15. **Package catalogue.** Separate available, installed and update-ready packages using authoritative metadata.

### 4. System surfaces and utilities

16. **Package details.** Show version, source, signature and dependencies before install.
17. **Install/update transaction.** Show plan, real progress and completion receipt only after success.
18. **DuckBridge game library.** List configured game entries and compatibility route; distinguish discovered from verified launchable.
19. **Compatibility profile editor.** Expose only configured and installed Wine/Proton or other profile options.
20. **Native system monitor.** Present CPU, memory and process facts only from a connected provider with timestamps and units.

### 5. Trust, accessibility and recovery

21. **Hardware inventory.** Show detected devices and provenance; never resemble a driver modification action.
22. **Terminal workspace.** Provide scoped terminal output and safe command-history controls.
23. **Accessibility hub.** Centralize text scale, high contrast, keyboard access and reduced-motion preferences.
24. **AI agent sandbox panel.** Display granted tool/filesystem/network scope and approval boundaries; default to least privilege.
25. **Shell capability ledger.** Mark features UI, backend, policy or native gate using the existing shell maturity model.

### 6. Desktop personalization

26. **Theme and appearance.** Offer dark/light and optional Mora material profile without changing semantics.
27. **Quick settings.** Expose only settings backed by actual shell preferences or providers.
28. **Notification centre.** Group genuine local notifications by time/source; show a clear no-provider state.
29. **Focus and quiet mode.** Set a shell-local focus state and clear duration/cancel actions.
30. **Keyboard shortcut map.** Search and edit supported shortcuts with collision detection and reset.

### 7. Data and operations

31. **Search and facets.** Search only supported/indexed sources; display scope and index freshness.
32. **Batch rename planner.** Preview every proposed name and conflict before applying.
33. **File conflict dialog.** Show both paths, metadata and safe options; do not auto-overwrite.
34. **Session save/restore.** Persist supported layout state and identify geometry that cannot yet be restored.
35. **Update status surface.** Separate update metadata, downloaded package, verification and applied version.

### 8. Motion and performance

36. **Boot diagnostics.** Present boot-stage evidence with source, timestamp and severity.
37. **Eco profile.** Reduce nonessential animation and refresh while preserving status visibility.
38. **Reduced-motion mode.** Remove spatial movement and use immediate state changes.
39. **High-DPI layout.** Keep text, icons, focus rings and drag handles usable at 100–200%.
40. **Touch/compact mode.** Reflow navigation for touch without shrinking targets.

### 9. Safety and recovery

41. **Privacy and permission centre.** Show granted capabilities, requesting app and revocation path where supported.
42. **Session/startup manager.** Show actual startup entries and current session state, never fake service controls.
43. **Recovery and undo centre.** Expose reversible actions and verified restore points with scope and age.
44. **Offline/degraded state.** Explain what remains usable without network, service or provider access.
45. **Error recovery guidance.** Link a concrete next step to each error while retaining the diagnostic.

### 10. Interaction polish

46. **Context menus.** Keep actions beside the selected object and include keyboard equivalents.
47. **Drag-and-drop handoff.** Preview target and resulting action before accepting a file or app handoff.
48. **Command history.** Retain bounded local history with clear deletion/privacy controls.
49. **First-run setup.** Guide language, scale, input and privacy without forcing account/cloud setup.
50. **Status and maturity labels.** Distinguish implemented, UI preview, backend, policy-only, native gate and unsupported.

## 7. Architecture and capability truth

The shared design system owns presentation tokens, layout, navigation, interaction states, accessibility and motion. Product code owns domain state, validation, execution, data provenance, permissions and persistence. Theme changes never alter application behavior or protocol meaning.

If a feature needs a native compositor, device provider, background service, remote API, audio engine, compiler, privileged broker or another unavailable dependency, the UI must label that maturity boundary. Use explicit labels such as **Implemented**, **UI preview**, **Backend**, **Policy only**, **Native gate**, **Planned** and **Unsupported**; update them only with evidence.

## 8. Definition of Done

A UI/UX change is ready only when it uses semantic tokens and shared geometry; defines normal, hover, pressed, selected, disabled, focus, error and warning states; passes keyboard and accessible-name review; meets contrast targets in supported themes; survives 200% scaling, narrow layout and localization; honors Reduced Motion and Eco; represents empty/loading/partial/stale/failure states truthfully; preserves domain behavior and permissions; and records automated tests separately from manual platform checks.

A design document alone does not mark a feature complete.

## 9. Maintenance

This file is the repository's single entry point for the 2026 unified UI/UX contract and its 50-pattern product inventory. Preserve linked source documents for detailed requirements and historical traceability. Do not add another competing palette or component canon without updating the shared source and validating affected adapters.
