# DAK ANTHEM Mobile — Folder Command Deck

**Purpose:** mobile system visual/interaction specification for the DAK ANTHEM experience.

**Maturity:** design profile and reusable visual tokens only; not a running mobile OS, native shell, compositor, resource API, haptic provider or restoration engine.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Discover mobile surfaces and interaction contracts | Today/workspace, module surface, command bar, quick input, timeline/history, accessibility profiles |
| **Center — Context Workbench** | Preview layout and interaction at a target viewport | Responsive composition, touch targets, keyboard/stylus parity, profile and gesture preview |
| **Right — Live State, Schema & Execution Log** | Show whether data is real, simulated or unavailable | Token/profile version, viewport, motion/contrast mode, provider status, input capability and evidence |

## Capability Index

- **Today/workspace:** glanceable summary, recent activity and pinned apps; actual system data requires native providers.
- **Module surface:** data-first framed panels, tabs and accessible state indications.
- **Command bar:** bottom-reachable actions, launcher and contextual labels.
- **Quick input:** on-screen keyboard is the baseline; handwriting/stylus is optional.
- **Timeline control:** history browsing only. It must not imply rollback or restoration unless a separate trusted provider implements that workflow.
- **Accessibility:** 44×44 CSS px minimum touch target, high-DPI/text scaling, keyboard/touch parity, reduced motion, high contrast and screen-reader labels.

## Context Workbench

The preview must test 320 px and wider layouts, landscape reflow, dynamic text, 100/125/150/200% scaling, touch/keyboard parity and accessibility states. Reduced Motion removes glitch, shake, scanline sweeps and parallax; no strobing or perpetual scanning.

## Live State, Schema & Execution Log

- **Observed:** viewport/input/environment facts supplied by an actual device or browser host.
- **Derived:** layout decisions, reachability and selected visual profile.
- **Pending:** mobile compositor, native shell, system input/gesture routing, haptics, handwriting, real resource telemetry and secure restore flow.
- **Unknown:** battery, CPU, memory, temperature and connectivity when no trusted system provider is attached.

The design standard explicitly marks the current artwork as a concept. CPU/RAM/battery/temperature values must never be fabricated; unavailable values remain unavailable.

## Safety and product boundary

The profile is exclusive to DAK ANTHEM mobile; it must not restyle unrelated desktop or other first-party apps. PURGE is not a real operation. Time-Slide is history navigation, not unrestricted rollback. Any restoration needs preview, confirmation, capability authorization and recovery evidence.

## Verification status

Visual/token validation and responsive/accessibility review are design evidence only. They do not establish a working mobile compositor, OS install image, physical device support or live sensor telemetry.
