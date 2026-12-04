# DAK ANTHEM Mobile — visual system v1.0

**Product boundary:** this profile is exclusively for the DAK ANTHEM mobile operating-system experience. It does not restyle the DAK / Mora desktop shell, the kernel UI contracts or unrelated Ivan-VHS products.

## Design thesis

DAK ANTHEM is a modern mobile system with the physical clarity of a 2003 Pocket PC. Its visual language layers four periods:

- **1993 — instrument geometry:** explicit frames, grid coordinates, status bands, readable scale marks and direct instrumentation.
- **2003 — PDA ergonomics:** command bars, folder-like tabs, compact Today screen, tactile pressed states, local menus and stylus-friendly controls.
- **2016 — responsive composition:** reflow, coherent typography, progressive disclosure, clear iconography and consistent spacing.
- **2026 — adaptive OS quality:** dynamic type, high-DPI rendering, touch/keyboard parity, semantic status, reduce-motion, contrast modes, privacy surfaces and capability-aware system UI.

The objective is not to recreate a low-resolution device. It is to retain the clarity and directness of historical hardware while using modern rendering, input and accessibility standards.

## Core palette

| Token | Value | Meaning |
|---|---|---|
| chassis | `#0B0E11` | outer hardware / frame |
| screen | `#0F151C` | main display canvas |
| panel | `#16202A` | module panel |
| panel-raised | `#1E2B38` | selected / elevated controls |
| Spectre cyan | `#00B8D4` | active focus, connected and live states |
| Spectre blue | `#287DA8` | navigation and secondary signal |
| Cable amber | `#D99028` | attention, energy and time-slide state |
| Cable orange | `#D95427` | confirmed critical action, never routine decoration |
| alert red | `#C94B58` | failure, destructive action and emergency state |
| tactical olive | `#566A55` | secondary metadata and field context |
| primary text | `#E6F1F5` | high-contrast copy |
| secondary text | `#A7B8C4` | supporting copy |
| border | `#344452` | structural separation |

The original CHRONO-SPECTRE proposal uses more saturated signal colors. Production tokens are moderated for large-area surfaces; full-strength colors are reserved for small indicators and explicit actions. Never use color as the only status cue.

## Screen anatomy

1. **System rail:** time, connectivity, power and a clear active-profile label. Status content remains readable and does not rely only on glyphs.
2. **Today / workspace:** one glanceable summary, recent activity, pinned apps and contextual actions. Support compact, comfortable and touch-density modes.
3. **Module surface:** square-cornered or lightly chamfered frames, tab navigation and data-first hierarchy. Bevels communicate pressed controls only.
4. **Command bar:** reachable bottom actions, central launcher / pen affordance and context-sensitive command labels.
5. **Quick input:** on-screen keyboard first; stylus / handwriting is optional and never required to complete an operation.
6. **Timeline control:** a scrubber for browsing available history only. It must not imply time travel, rollback or restoration unless the backing operation actually implements and validates that behavior.

## Components and interaction contracts

- Controls target at least 44 × 44 CSS px on touch surfaces; compact visual density must not shrink hit areas.
- All focusable controls provide keyboard focus, pressed, selected, disabled, busy and error states.
- Press acknowledgement is immediate; panel changes are short and non-blocking.
- Hold gestures expose an equivalent accessible context-menu action.
- Haptic and sound feedback are preferences, respect silent mode, and have non-audio equivalents.
- Reduced Motion disables glitch, screen shake, scanline sweeps and spatial parallax. No strobe or perpetual scan animation.
- The LCD pixel-grid texture is optional, low-opacity and removed in high-contrast / reduced-transparency modes.
- Battery, CPU, RAM and temperature must be sourced from system providers; demo values are explicitly marked SIMULATED.
- The "virus monitor" is not malware detection. It is a metaphorical resource-pressure visualization only if tied to real CPU/memory data; name production component Resource Pressure.
- PURGE is not a real operation. Use a clearly named memory-management action only when the OS service and capability are implemented.
- A Time-Slide is history navigation, not an unrestricted restore mechanism. Restoration is a separate privileged workflow with preview, confirmation and recovery evidence.

## Visual materials

Use graphite and anodized metal as opaque baseline surfaces; subtle glass only for transient system layers with a strong opaque fallback. Fine coordinate grids, stamped IDs, warning hatching and 45-degree chamfers appear in technical modules, not behind body text or every app. The spectre-like cyan and cable-like amber are accents rather than a universal wallpaper.

Use original insignia and abstract hardware geometry. Do not copy franchise characters, logos, proprietary game HUDs or film stills.

## Product maturity and truth

This directory contains the DAK ANTHEM design profile and reusable tokens. They are not a claim that the mobile compositor, resource APIs, haptics, handwriting recognition, rollback engine or native shell are already implemented. Bind each visual indicator to a real service before shipping it.

## Acceptance

- mobile widths from 320 px upward and landscape reflow
- text scaling and high-DPI at 100%, 125%, 150% and 200%
- keyboard, touch and optional stylus parity
- contrast review for all semantic states
- reduced-motion, reduced-transparency and silent-mode behavior
- screen-reader labels and textual alternatives for charts / telemetry
- all data states tested: unknown, stale, unsupported, busy, success and failure
- design-only artwork is labelled as a concept, never as a live screenshot


## Reference concept

![DAK ANTHEM mobile Today screen concept — no live system metrics](anthem-shell-concept.svg)

The drawing is a concept illustration. Resource pressure and recent activity are shown as unavailable rather than represented with fabricated telemetry.
