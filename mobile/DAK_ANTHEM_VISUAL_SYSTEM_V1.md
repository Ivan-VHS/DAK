# DAK ANTHEM Mobile — BLACKLINE visual system v1.1

**Product boundary:** this profile is exclusively for the DAK ANTHEM mobile operating-system experience. It does not restyle the DAK / MORA desktop shell, kernel UI contracts or unrelated Ivan-VHS products.

## Design thesis

BLACKLINE is DAK ANTHEM's industrial instrument-panel language: black chassis, white information and a sharp Volt-lime command signal (`#D7FF00`). Neutral greys carry secondary information; red is reserved only for destructive/error semantics. It combines the directness of late-1990s instrumentation with compact 2003 PDA command bars, contemporary responsive composition and 2026 accessibility / privacy expectations.

The supplied BLACKLINE reference is the visual target: dense but legible modules, strong horizontal rules, squared frames, large condensed headings, small monospaced metadata, clear active tabs and an intentionally tactile hardware-console character. Recreate its design principles, not its exact device artwork or proprietary assets.

## Core palette

| Token | Value | Meaning |
|---|---|---|
| chassis | `#08090A` | outer hardware / graphite field |
| screen | `#101112` | primary display canvas |
| panel | `#191A1B` | module surface |
| panel-raised | `#242527` | selected / elevated controls |
| Volt | `#D7FF00` | brand slash, active tab and primary command |
| operational accent | `#D7FF00` | available / selected status, only when provider-backed |
| neutral | `#B7B7B7` | attention and pending state; do not imply warning severity by accent colour alone |
| steel | `#A5A7A6` | neutral signal / metadata |
| primary text | `#F0ECE4` | high-contrast copy |
| secondary text | `#C9C5BC` | supporting copy |
| muted text | `#999791` | tertiary labels |
| border | `#414245` | structural separation |

Use Volt sparingly: one active command, selected tab, title slash or primary action at a time. Black and white carry the structure; neutral greys are secondary. Never use color as the only status cue. Light appearance is a paper / graphite alternative; it preserves the same semantic red, olive and amber roles.

## Geometry and typography

- Use a near-black, lightly textured chassis around an opaque charcoal screen.
- Prefer square-cornered panels, thin neutral borders, horizontal rules and occasional red corner ticks. Avoid oversized rounded cards and large-area glass effects.
- Use a condensed heavy display face for module titles; use a neutral UI sans for paragraphs; reserve monospaced type for timestamps, IDs, status labels, resource values and terminal text.
- Establish hierarchy with scale, weight, alignment and spacing rather than shadows or gradients.
- Use CSS-only low-opacity grain / grid texture. It must not interfere with legibility, increase scrolling cost or animate continuously.

## Screen anatomy

1. **System rail:** current local clock plus explicit preview / provider state. Battery, connectivity and power values appear only when supplied by a real provider.
2. **Command header:** product identity, module name, red slash marker and a concise responsibility label.
3. **Command dashboard:** glanceable session state and provider-backed metrics. Missing metrics render as UNKNOWN / UNAVAILABLE, never as zero or plausible demo values.
4. **Module surface:** four primary modules — Command, Archive, Evidence and Terminal — with compact navigation and consistent headers.
5. **Command bar:** bottom-reachable primary actions with visible selected state and minimum touch targets.
6. **Local workspace:** recent activity, file categories and evidence timelines remain explicitly local / empty until a real source is connected.

## Primary module contracts

- **Command:** operational overview and capability status. CPU, RAM, storage, battery, temperature and network details require a timestamped provider. Without one, show UNKNOWN / NOT CONNECTED.
- **Archive:** projects, development, media, documents, knowledge and archive are categories only until a file provider is connected. Do not invent file counts, sizes, sync state or storage occupancy.
- **Evidence:** show source, timestamp, integrity and provenance for attached records. An empty source set is an empty state, not a fabricated case timeline.
- **Terminal:** diagnostic output may be illustrative, but it must be visibly labelled SIMULATION / PREVIEW. No arbitrary command execution, host shell access or implied kernel console is available from the PWA.

## MORA shell-control integration

DAK ANTHEM consumes the shared MORA shell-control contract (`mora.shell-control.v1`). It supports Auto, Hybrid and Manual control modes and the same fourteen independently selectable layers as desktop: theme, layout, density, navigation, windowing, material, motion, wallpaper, icons, typography, window chrome, dock position, dock size and input mode. The mobile default is MORA Dark + Tactical, touch input, bottom command bar and compact information density with touch targets preserved at 44 × 44 CSS px or larger. A user may change any layer or lock it in Hybrid mode; the phone layout must not override a locked preference except where an accessibility or platform safety constraint applies.

Classic XP is available as a MORA visual profile, not a separate theme brand. It can bring the familiar blue window chrome, friendly surfaces and dimensional controls into selected app panels while the OS-level Today surface remains mobile-first.

## Components and interaction contracts

- Controls target at least 44 × 44 CSS px on touch surfaces; compact visual density must not shrink hit areas.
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

The BLACKLINE page and the main PWA index are host-side visual shells. They do not establish a native compositor, kernel session, filesystem mount, evidence database, command interpreter, radio controller or privileged device operation. Bind every live-looking indicator to a real service before shipping it; otherwise show an explicit unavailable state.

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
- PWA theme overrides: `mobile-dak/blackline-theme.css`
- Installed PWA entry point: `mobile-dak/blackline.html`
