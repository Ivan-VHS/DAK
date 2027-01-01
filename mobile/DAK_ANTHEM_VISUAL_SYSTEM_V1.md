# DAK ANTHEM Mobile — BLACKLINE visual system v1.1

**Product boundary:** DAK ANTHEM is the mobile product of the Ivan-VHS ecosystem and uses the unified **MORA** design language. Its phone-first composition, input ergonomics and mobile-specific components are platform adaptations—not a separate visual identity. MORA also governs desktop and tablet shells. Kernel UI and native service contracts remain separate from visual styling.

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

The DAK ANTHEM mobile profile uses MORA Dark with the Tactical visual profile by default. Spectre cyan is the focused brand signal; amber means attention, orange is reserved for explicit critical confirmation, red means failure/destructive action, olive is secondary field metadata and green means success. These are semantic roles inside MORA—not a competing palette identity. Large-area surfaces stay restrained. Never use color as the only status cue.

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

## Reference concept

![DAK ANTHEM mobile Today screen concept — no live system metrics](anthem-shell-concept.svg)

The drawing is a concept illustration. Resource pressure and recent activity are shown as unavailable rather than represented with fabricated telemetry.


## Retro-Future Luxury interaction skin

The MORA-native material extension is available from `mobile/anthem.tokens.css`. Mobile components can use `anthem-system-rail`, `anthem-today-hero`, `anthem-commandbar`, `anthem-softkey` and `anthem-module-tab` as reusable class contracts. They map to MORA theme/profile tokens and keep mobile geometry independent from desktop window geometry.

The command bar has a 48 px minimum height, explicit left/right command affordances and a separate central launcher/pen affordance. Safe-area insets are included. The title band and Today card can use restrained metal edges and a single specular highlight, while evidence/data panels stay opaque.

The S60 / Pocket PC softkey idiom is an additional fast interaction path; it is never the only way to activate a command. Android/iPhone touch, keyboard, accessibility and system-back paths remain first-class. The mobile adapter shares color semantics with MORA; it does not claim to implement the native mobile compositor or OS services.
