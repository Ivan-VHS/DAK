# UTKA Unified UI/UX 2026 — VentuSample Workstation

**Product:** VentuSample Workstation  
**Purpose:** Deterministic offline audio generation and sample production.  
**Status:** canonical design contract and 50-pattern product UX inventory; this file is not proof that every listed surface is implemented.

## 1. Unified direction

The shell uses the unified dark/ivory/gold system; waveform, spectrum, meter and audio content retain purpose-specific colors and are never recolored as brand chrome. The UI remains separate from DSP and worker paths.

All products share one interaction grammar: task-first hierarchy, visible state, predictable navigation, honest progress, progressive disclosure, reusable components, keyboard access, high-DPI behavior and restrained motion. The common language is modern technical editorial design: precise grids, quiet surfaces, sharp typographic hierarchy, fine borders, purposeful density and one focused accent rather than decorative noise.

The shared system does not force the same screen layout onto every product. An editor remains an editor, an evidence inspector remains read-only, a mathematical reader remains editorial, an audio workstation remains a production surface, and KUNGEN remains a learning system.

## 2. Consolidated source documents

- docs/UI_UX_SYSTEM.md
- docs/UI_UX_2026_CONVERGENCE.md where present
- docs/UI_UX_CODEX_40026.md where present
- docs/CRATE_PRODUCTION_SUITE.md
- design-system/IVHS_COLOR_SYSTEM_V1.md
- design-system/TYPOGRAPHY_SYSTEM_V1.md

When documents disagree, preserve product semantics, safety/privacy boundaries and actual implementation evidence first; then apply the common interaction/accessibility contract; then the repository's canonical semantic tokens; then product-owned visual identity; and only then optional decorative profiles. Older visual systems are retained as adapters or references, not as competing button, navigation, spacing, focus or motion standards.

## 3. Shared visual foundation

- **Palette:** use the repository's canonical semantic token source. UTKA technical shells use IVHS Triad 22 black/white/yellow; explicitly owned identities such as Kaskad and KUNGEN retain their own brand accents.
- **VentuSample product variant:** the Qt workstation uses the product-owned Lobster Noir palette (`#200C0C`, `#E95D5B`, `#0A0809`, `#560E11`, `#443D3E`) with white foreground text. It keeps the same interaction, spacing, focus, contrast and motion contracts; only the product chrome and component surfaces change. Waveforms, spectra, meters and measured audio content keep their meaningful data colors.
- **Typography:** follow UTS-30 where adopted. Inter for interface; IBM Plex Sans for technical hierarchy; JetBrains Mono / IBM Plex Mono for code, IDs and measurements; Literata/PT Serif for sustained research reading. Decorative faces are restricted to short identity artwork.
- **Geometry:** 4 px base scale; preferred steps 4, 8, 12, 16, 24, 32 and 48 px; 8 px is the common layout rhythm.
- **Targets:** 40–44 logical px for frequent desktop actions; 44 px minimum where practical for touch and 48 dp for touch-first surfaces.
- **Surfaces:** stable opaque panels for code, logs, measurements, formulas, waveforms, evidence and tables. Translucency is optional shell chrome only, with an opaque fallback.
- **Composition:** one primary task surface, one contextual inspector and secondary navigation/tools that can collapse.

Semantic roles are named: `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `onBrand`, `focus`, `selection`, `success`, `warning`, `error` and `info`. Status always has text/icon/shape alongside colour; the default Triad theme uses yellow as a focused action signal, not long-form body text; text on yellow is dark ink. Lobster Noir uses coral as its focus/action signal with dark ink on coral.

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

### 1. Session and sound identity

01. **Production home.** Open recent sessions, saved profiles and last exports without fabricating activity.
02. **Session header.** Show name, seed identity, profile and dirty state in one stable context bar.
03. **Sound identity selector.** Choose a documented style profile and preview parameters before generation.
04. **Seed control.** Expose deterministic seed, copy and lock actions; show when a change alters the render.
05. **Tempo and meter panel.** Display BPM, time signature and bar count with explicit units and validation.

### 2. Generation and arrangement

06. **Pattern grid.** Edit step/event placement with snap, selection and keyboard alternatives.
07. **Groove editor.** Expose swing and timing offsets numerically with a resettable baseline.
08. **Drum voice browser.** Browse installed drum voices and samples with local availability.
09. **Melody/phrase editor.** Edit generated note/phrase data while distinguishing source and generated state.
10. **Bass/low-end panel.** Group bass controls without hiding clipping or level warnings.

### 3. Editing and sound shaping

11. **Arrangement timeline.** Place patterns and sections in a readable, zoomable sequence.
12. **Track/layer list.** Show role, mute, solo and output routing using explicit state labels.
13. **Mixer channels.** Expose gain, pan, mute and solo with numeric entry and visible focus.
14. **Master chain.** Group mastering controls and report real processing order.
15. **Metering panel.** Show actual peak/RMS values and units; no decorative recoloring.

### 4. Source and sampling

16. **Waveform canvas.** Render the source/output waveform from audio data on an opaque high-contrast canvas.
17. **Spectral view.** Display computed spectral data with scale, unit and provenance.
18. **Source import.** Accept supported PCM16 WAV and show sample rate, channels and duration.
19. **Source provenance.** Keep original and derived sample identities visible through editing.
20. **Chop/slice editor.** Mark slice boundaries with precise time/sample positions and undoable edits.

### 5. Pads and variation

21. **Slice audition.** Preview a slice without changing deterministic source or session seed.
22. **Pitch/resample controls.** Expose semitone/resampling parameters with exact values and range validation.
23. **Time-stretch preview.** Show supported mode and quality constraints before deriving audio.
24. **Sample pad bank.** Assign slices to pads with clear mapping, selection and keyboard triggers.
25. **Pad performance view.** Display pad state/input feedback without unbounded animation.

### 6. Packs and stems

26. **Variation browser.** Compare generated variations while keeping seed/profile differences explicit.
27. **Cohesive pack builder.** Assemble related loops, chops, stems and metadata into one named pack.
28. **Stem selection.** Choose melody, drums, bass and phrase stems with duration/format details.
29. **Pack browser.** Search and filter generated packs/loops/stems with provenance.
30. **Metadata editor.** Edit pack, source, seed and licensing metadata separately from audio samples.

### 7. Render and export

31. **Render queue.** List waiting/running/completed/failed renders with configuration identity.
32. **Render progress.** Use measured progress only; otherwise show an honest indeterminate state.
33. **Duplicate-render guard.** Prevent accidental duplicate render for unchanged job while allowing deliberate rerender.
34. **Render cancellation.** Offer cancel only at a safe worker boundary and explain partial-output handling.
35. **Export destination.** Show exact local destination and filename before writing.

### 8. Quality and comparison

36. **Format/rate selector.** Expose supported formats, bit depth, sample rate and channel layout.
37. **Loudness/peak report.** Show measured output values with units and no unsupported mastering claim.
38. **A/B comparison.** Switch between two real renders with aligned playback position and clear identity.
39. **History/snapshots.** Restore named session snapshots and show changed parameters.
40. **Repeatability receipt.** Record seed, profile, engine version and parameters for each deterministic render.

### 9. Access and performance

41. **Settings/themes.** Persist UI appearance independently from sound profile, seed and render behavior.
42. **Shortcut/transport map.** Expose keyboard mappings and transport state without stealing editor focus.
43. **Accessible labels.** Associate names, units and ranges with controls, pads and meters.
44. **High-DPI layout.** Scale waveform tools, pad targets and control labels without clipping.
45. **Reduced motion/Eco.** Remove decoration and keep audio rendering on worker paths.

### 10. Reliability and boundaries

46. **Audio-device status.** Show actual configured device/rate/availability; distinguish offline rendering from playback.
47. **Offline-first state.** Explain that generation is local and does not require a network provider.
48. **Session recovery.** Recover last saved session without silently regenerating or overwriting audio.
49. **Render error inspector.** Separate invalid parameters, unsupported source, worker failure and export errors.
50. **Operation provenance.** Bind every result to source, render configuration and engine build identity.

## 7. Architecture and capability truth

The shared design system owns presentation tokens, layout, navigation, interaction states, accessibility and motion. Product code owns domain state, validation, execution, data provenance, permissions and persistence. Theme changes never alter application behavior or protocol meaning.

If a feature needs a native compositor, device provider, background service, remote API, audio engine, compiler, privileged broker or another unavailable dependency, the UI must label that maturity boundary. Use explicit labels such as **Implemented**, **UI preview**, **Backend**, **Policy only**, **Native gate**, **Planned** and **Unsupported**; update them only with evidence.

## 8. Definition of Done

A UI/UX change is ready only when it uses semantic tokens and shared geometry; defines normal, hover, pressed, selected, disabled, focus, error and warning states; passes keyboard and accessible-name review; meets contrast targets in supported themes; survives 200% scaling, narrow layout and localization; honors Reduced Motion and Eco; represents empty/loading/partial/stale/failure states truthfully; preserves domain behavior and permissions; and records automated tests separately from manual platform checks.

A design document alone does not mark a feature complete.

## 9. Maintenance

This file is the repository's single entry point for the 2026 unified UI/UX contract and its 50-pattern product inventory. Preserve linked source documents for detailed requirements and historical traceability. Do not add another competing palette or component canon without updating the shared source and validating affected adapters.
