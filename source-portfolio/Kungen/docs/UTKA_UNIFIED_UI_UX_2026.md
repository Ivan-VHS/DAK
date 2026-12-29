# UTKA Unified UI/UX 2026 — KUNGEN Learning System

**Product:** KUNGEN Learning System  
**Purpose:** Okinawan New-School Shotokan school, method and digital textbook.  
**Status:** canonical design contract and 50-pattern product UX inventory; this file is not proof that every listed surface is implemented.

## 1. Unified direction

Use KUNGEN PRISM FIELD as the product identity: Kungen Violet, Haze Grey, Kungen White and Raven Black; Point Field, HORIZON FIELD and limited Prism Facets. Share interaction and accessibility rules with UTKA, but do not recolor KUNGEN to UTKA yellow.

All products share one interaction grammar: task-first hierarchy, visible state, predictable navigation, honest progress, progressive disclosure, reusable components, keyboard access, high-DPI behavior and restrained motion. The common language is modern technical editorial design: precise grids, quiet surfaces, sharp typographic hierarchy, fine borders, purposeful density and one focused accent rather than decorative noise.

The shared system does not force the same screen layout onto every product. An editor remains an editor, an evidence inspector remains read-only, a mathematical reader remains editorial, an audio workstation remains a production surface, and KUNGEN remains a learning system.

## 2. Consolidated source documents

- docs/design/visual-identity.md
- docs/design/brand-system-spec-v2.md
- docs/design/kungen-semiuzor-editorial-system.md where present
- README.md (school structure, technique catalogue and terminology)
- shared editorial shell UX and accessibility principles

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

### 1. School portal and learning navigation

01. **KUNGEN home.** Present school identity, learning path and editorial navigation using official brand tokens.
02. **Curriculum map.** Organize kihon, kata, kumite and supporting modules with clear prerequisites.
03. **Student learning path.** Show selected level, next study item and required review without gamified pressure.
04. **Glossary navigator.** Separate verified Japanese/Okinawan terms from author-created KUNGEN terminology.
05. **School identity page.** Explain the modern synthesis and distinguish it from historical lineage claims.

### 2. Technique and curriculum library

06. **Kihon catalogue.** Browse techniques by stance, hand/foot action, direction and training purpose.
07. **Technique detail card.** Show name, purpose, start/end positions, safety and source status.
08. **Technique phase viewer.** Break movement into preparation, execution, control and recovery phases.
09. **Body-mechanics diagram.** Show alignment, centre of mass and joint direction with teaching annotations.
10. **Footwork map.** Represent step direction, stance transitions and weight transfer as a readable path.

### 3. Forms and combinations

11. **Stance library.** Compare base/transitional/conditioned stances with profile and balance notes.
12. **Hand technique library.** Organize punches, blocks, parries and open-hand actions by line/function.
13. **Kicking technique library.** Organize kicks by chamber, trajectory, support leg and recovery.
14. **Kata index.** List formal sequences with level, purpose and study status.
15. **Kata viewer.** Provide sequence navigation with count, orientation and tempo markers.

### 4. Bunkai and partner practice

16. **Bunkai study panel.** Connect kata segments to documented application hypotheses and limitations.
17. **Kumite progression.** Separate solo prep, cooperative drills, constrained partner work and supervised sparring.
18. **Renkei sequence catalogue.** Display compact authored 4–7 action combinations as learning sequences.
19. **Combination timeline.** Show each action with transition, target line and recovery marker.
20. **Combination branching.** Compare approved variations without collapsing them into one ambiguous sequence.

### 5. Movement analysis

21. **Transition matrix.** Show how techniques connect and identify incompatible/unsafe transitions.
22. **Distance and timing map.** Teach maai, entry distance and timing with explicit labels.
23. **Angle/evasion map.** Show short-step displacement and the intended new line of position.
24. **Impact-line visualization.** Identify trajectory/alignment without suggesting uncontrolled power.
25. **Support-leg mechanics.** Explain support-leg balance and pivot requirements for relevant kicks.

### 6. Training and safety

26. **Partner drill card.** State both roles, start position, action limits, speed and stop signal.
27. **Partner safety briefing.** Require consent, protective equipment and controlled intensity for the drill.
28. **Throwing/falling module.** Present prerequisites, mat conditions and supervised progression.
29. **Practice interval timer.** Offer optional timing without beat-driven or coercive interaction.
30. **Lesson planner.** Compose a lesson from curriculum items with level and time context.

### 7. Instructor and assessment

31. **Instructor notes.** Keep private coaching notes distinct from public technique text and student records.
32. **Student practice log.** Record date and studied item without implying objective mastery.
33. **Assessment rubric.** Use observable criteria for posture, path, balance, timing, control and recovery.
34. **Level/prerequisite gate.** Explain required foundations before advanced material.
35. **Safety stop state.** Provide prominent stop action and instruction to discontinue unsafe practice.

### 8. Media and visual teaching

36. **Training media player.** Offer step, replay and speed controls with captions and reduced-motion alternatives.
37. **Multi-angle image viewer.** Switch supplied angles with consistent scale and orientation labels.
38. **Diagram annotation layer.** Show numbered points, axes and paths while keeping base illustration legible.
39. **Terminology/transliteration.** Display Japanese script, romaji and Ukrainian/English meaning with provenance.
40. **Editorial citation panel.** Separate historical sources, traditional terms and author-developed method.

### 9. Brand and content design

41. **Point Field navigation.** Use the official point-grid grammar for progress/sequence only when it conveys structure.
42. **Prism Facet illustration.** Limit facets to a few information planes and keep official mark unchanged.
43. **HORIZON FIELD layout.** Use deliberate negative space around technique illustrations and safety notes.
44. **Reading mode.** Offer distraction-reduced textbook reading with stable line length and contrast.
45. **Search and filters.** Search techniques, kata, sequences, body area and level with clear scope.

### 10. Publishing and accessibility

46. **Offline textbook state.** Show downloaded lesson availability and update time without implying live sync.
47. **Localization/script fallback.** Preserve Cyrillic, Japanese and Latin glyph coverage with reliable fallback fonts.
48. **Keyboard/touch access.** Support sequence navigation, media controls and large touch targets.
49. **Reduced motion.** Use static movement diagrams and respect system reduced-motion settings.
50. **Content review workflow.** Track author, terminology, safety and publication review separately.

## 7. Architecture and capability truth

The shared design system owns presentation tokens, layout, navigation, interaction states, accessibility and motion. Product code owns domain state, validation, execution, data provenance, permissions and persistence. Theme changes never alter application behavior or protocol meaning.

If a feature needs a native compositor, device provider, background service, remote API, audio engine, compiler, privileged broker or another unavailable dependency, the UI must label that maturity boundary. Use explicit labels such as **Implemented**, **UI preview**, **Backend**, **Policy only**, **Native gate**, **Planned** and **Unsupported**; update them only with evidence.

## 8. Definition of Done

A UI/UX change is ready only when it uses semantic tokens and shared geometry; defines normal, hover, pressed, selected, disabled, focus, error and warning states; passes keyboard and accessible-name review; meets contrast targets in supported themes; survives 200% scaling, narrow layout and localization; honors Reduced Motion and Eco; represents empty/loading/partial/stale/failure states truthfully; preserves domain behavior and permissions; and records automated tests separately from manual platform checks.

A design document alone does not mark a feature complete.

## 9. Maintenance

This file is the repository's single entry point for the 2026 unified UI/UX contract and its 50-pattern product inventory. Preserve linked source documents for detailed requirements and historical traceability. Do not add another competing palette or component canon without updating the shared source and validating affected adapters.
