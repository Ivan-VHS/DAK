# DAK Anthem Mobile — Lanthem visual system v1.2

**Product boundary:** Lanthem is the user-facing shell for the DAK Anthem mobile operating system. It does not inherit Mora's desktop composition or desktop windowing model. BLACKLINE remains a legacy industrial visual profile within Lanthem, not the name of the mobile shell.

## Design thesis

This v1.2 contract supersedes the earlier BLACKLINE-specific red/olive/amber palette and 44px control-size guidance for active Lanthem surfaces. Legacy identifiers and ABI fields remain intact during migration.

Lanthem uses DAK's shared black / white / signal-yellow brand: black structural surfaces, white information, a restrained `#FFE600` action/focus signal and neutral greys. BLACKLINE contributes its industrial instrument-panel geometry, condensed headings, monospaced metadata and compact PDA command grammar as an optional Lanthem material profile. Lanthem combines those references with contemporary responsive composition and accessibility/privacy expectations.

The supplied BLACKLINE reference is the visual target: dense but legible modules, strong horizontal rules, squared frames, large condensed headings, small monospaced metadata, clear active tabs and an intentionally tactile hardware-console character. Recreate its design principles, not its exact device artwork or proprietary assets. This visual system belongs to the standalone DAK Anthem mobile operating system; it is not a media-player skin or an extension of the Mora desktop shell.

## Core palette

| Token | Value | Meaning |
|---|---|---|
| chassis | `#080808` | outer mobile frame and primary dark field |
| screen | `#101010` | primary display canvas |
| panel | `#151515` | module surface |
| panel-raised | `#202020` | selected / elevated controls |
| signal | `#FFE600` | active navigation, primary action, focus and selected state |
| neutral | `#FFFFFF` | primary text and inverse control foreground |
| secondary text | `#D8D8D8` | supporting copy |
| muted text | `#A6A6A6` | tertiary labels |
| border | `#3A3A3A` | structural separation |

The light profile reverses the neutral surfaces and uses dark text; signal yellow remains an action/focus colour and must not be used as small text on a white background. The former red/olive/amber BLACKLINE values remain documented for archival reference only; the v1.2 Lanthem adapter maps their legacy ABI slots to signal/neutral semantics without changing the struct layout.

## Geometry and typography

- Use a near-black, lightly textured chassis around an opaque charcoal screen.
- Prefer square-cornered panels, thin neutral borders, horizontal rules and occasional yellow corner ticks. Avoid oversized rounded cards and large-area glass effects.
- Use a condensed heavy display face for module titles; use a neutral UI sans for paragraphs; reserve monospaced type for timestamps, IDs, status labels, resource values and terminal text.
- Establish hierarchy with scale, weight, alignment and spacing rather than shadows or gradients.
- Use CSS-only low-opacity grain / grid texture. It must not interfere with legibility, increase scrolling cost or animate continuously.

## Screen anatomy

1. **System rail:** current local clock plus explicit preview / provider state. Battery, connectivity and power values appear only when supplied by a real provider.
2. **Command header:** product identity, module name, signal-yellow slash marker and a concise responsibility label.
3. **Command dashboard:** glanceable session state and provider-backed metrics. Missing metrics render as UNKNOWN / UNAVAILABLE, never as zero or plausible demo values.
4. **Module surface:** four primary modules — Command, Archive, Evidence and Terminal — with compact navigation and consistent headers.
5. **Command bar:** bottom-reachable primary actions with visible selected state and minimum touch targets.
6. **Local workspace:** recent activity, file categories and evidence timelines remain explicitly local / empty until a real source is connected.

## Primary module contracts

- **Command:** operational overview and capability status. CPU, RAM, storage, battery, temperature and network details require a timestamped provider. Without one, show UNKNOWN / NOT CONNECTED.
- **Archive:** projects, development, media, documents, knowledge and archive are categories only until a file provider is connected. Do not invent file counts, sizes, sync state or storage occupancy.
- **Evidence:** show source, timestamp, integrity and provenance for attached records. An empty source set is an empty state, not a fabricated case timeline.
- **Terminal:** diagnostic output may be illustrative, but it must be visibly labelled SIMULATION / PREVIEW. No arbitrary command execution, host shell access or implied kernel console is available from a browser-hosted preview.

## Independent Anthem shell and design preferences

DAK Anthem owns its mobile shell, navigation, lifecycle and system experience. It may consume versioned, portable DAK design-preference values through an explicit adapter (theme, layout, density, navigation, material, motion, icons, typography and input mode), but it does not inherit Mora's desktop shell or desktop windowing model. Anthem preferences remain independently persisted and are adapted to phone, tablet, foldable and other mobile profiles.

The default mobile profile uses Lanthem's black/white/yellow semantic palette; BLACKLINE is an optional industrial geometry/material profile, touch-first input, a bottom-reachable command bar and compact information density while preserving touch targets of at least 48 × 48 dp on native mobile surfaces. Tablet and foldable layouts reflow according to viewport, posture, input devices and accessibility scale rather than stretching a phone screen. Optional visual profiles may be shared as design references; they do not change Anthem's operating-system identity.

## Components and interaction contracts

- Primary controls target at least 48 × 48 dp on touch surfaces; compact visual density must not shrink hit areas.
- All focusable controls provide keyboard focus, pressed, selected, disabled, busy and error states.
- Press acknowledgement is immediate; panel changes are short and non-blocking.
- Hold gestures expose an equivalent accessible context-menu action.
- Haptic and sound feedback are preferences, respect silent mode, and have non-audio equivalents.
- Reduced Motion disables glitch, screen shake, scanline sweeps and spatial parallax. No strobe or perpetual scan animation.
- Texture is low-opacity and removed in high-contrast mode.
- The battery, CPU, RAM, storage, temperature and connectivity indicators must be sourced from system providers; preview values are not live data.
- PURGE is not a real operation. Use a clearly named memory-management action only when the OS service and capability are implemented.
- A Time-Slide is history navigation, not an unrestricted restore mechanism. Restoration is a separate privileged workflow with preview, confirmation and recovery evidence.

## Product maturity and truth

The Lanthem PWA, BLACKLINE artwork, command-deck preview and semantic mobile scene definitions are design and host-side UI artifacts. They do not establish a native compositor, booted kernel session, filesystem mount, evidence database, command interpreter, radio controller or privileged device operation. Bind every live-looking indicator to a real service before shipping it; otherwise show an explicit unavailable state.

## Acceptance

- mobile widths from 320 px upward and landscape reflow
- text scaling and high-DPI at 100%, 125%, 150% and 200%
- keyboard, touch and optional stylus parity
- contrast review for all semantic states
- reduced-motion, reduced-transparency and silent-mode behavior
- screen-reader labels and textual alternatives for charts / telemetry
- all data states tested: unknown, stale, unsupported, busy, success and failure
- offline cache includes the shared visual tokens and local theme stylesheet
- design-only artwork is labelled as a concept, never as a live screenshot

## Shared implementation

- Semantic palette and base components: `anthem.tokens.css`
- Mobile interaction and responsive design brief: `COMMAND_DECK.md`
- Home surface: `src/web-surfaces/mobile-dak-index.rpr`
- Control Center: `src/web-surfaces/mobile-dak-blackline.rpr`
- Device setup and update center: `src/web-surfaces/mobile-dak-downloads.rpr`
- Device qualification and non-writing bring-up: `bringup/README.md`
