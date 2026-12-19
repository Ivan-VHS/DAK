# DAK / MORA — Unified Desktop Shell Specification v1

**Status:** consolidated product and implementation specification  
**Owner:** Ivan-VHS / DAK  
**Shell:** MORA  
**Product:** DAK OS  
**Updated:** 2026-12-07  
**Source sample:** user-provided one-page desktop composition, page 1  
**Normative rule:** this document consolidates the existing shell direction; it does not promote a preview, host process, or Reaper policy into a kernel service.

---

## 1. Product decision

MORA is the single desktop shell and user workspace of DAK OS. It owns the presentation and orchestration of the desktop: Home, application discovery, workspaces, window overview, dock/taskbar, notifications, quick settings, settings, and contextual tools.

The shell has one product identity and one application catalogue. Browser preview, host-native adapter, Reaper policy, native backend, and the future DAK kernel desktop are implementation layers of the same product—not competing shells.

**Canonical separation**

| Layer | Responsibility | What it does not prove |
|---|---|---|
| MORA presentation | Draws the desktop, app surfaces, navigation, widgets and interaction feedback | Kernel permissions, device control or process isolation |
| Reaper policy | Validates workspace, window, session, theme, event and command decisions | Pixel rendering, capability creation or privileged effects |
| Native user-space mechanisms | Performs bounded host operations behind explicit APIs and user confirmation | Kernel ownership while running on another host OS |
| DAK kernel services | Owns process identity, sessions, memory, IPC, capabilities, input, display and compositor | Nothing is considered delivered without target evidence |
| Applications/workbenches | Own their task-specific UI and data under declared permissions | Shell-wide or kernel authority |

DAK owns every operating-system-specific source, contract, test, integration and release artifact. Reaper remains the programming language/toolchain and policy language; it does not own the DAK product or OS architecture.

## 2. What the supplied screen contributes

The supplied PDF contains one desktop screen (page 1). It is a useful spatial skeleton, not a finished UI specification:

- a horizontal top status strip, with the Start affordance on the left and clock on the right;
- a vertical app-launch strip on the left;
- three floating diamond-shaped controls/widgets in the upper-right area;
- a broad bottom dock/taskbar with separated functional groups;
- a large, quiet central working area.

The final shell keeps those five relationships and gives each region a clear job. It does not copy the oversimplified placeholder squares or leave the diamonds as unlabeled decoration.

### Final desktop composition

1. **Top system bar** — MORA mark/Start, current workspace and context, global search, notifications, quick settings, session/profile and date/time.
2. **Left application rail** — compact icon-first access to pinned and recent apps. Expands to a labeled launcher with categories, favourites and search. This is the permanent navigation anchor.
3. **Central workspace** — the primary working canvas. It contains the current context, open windows, recent items, pinned tools and optional workspace overview. It must remain visually dominant and uncluttered.
4. **Right Orbit rail** — three compact, clearly labeled quick surfaces inspired by the three diamonds in the sample: current context, personal focus/next task, and a provider-backed system summary. The diamond is a small visual marker or tile silhouette; text and controls remain upright and readable.
5. **Bottom dock/taskbar** — pinned apps, active windows and minimized windows, grouped by separators. Active, attention, progress and unavailable states must be distinct. Progress is shown only when an app publishes a valid task-progress event.

### Layout behavior

| Display class | Layout |
|---|---|
| Wide desktop | Full left rail, central canvas, right Orbit rail and bottom dock |
| Compact desktop | Left rail collapses to icons; Orbit rail becomes a narrow tray; dock retains essential items |
| Small window / tablet | Navigation becomes a compact rail or drawer; Orbit becomes stacked cards; dock becomes a touch-safe bottom bar |
| Phone | MORA desktop composition is not squeezed into a phone. The mobile product uses its own DAK ANTHEM layout and the shared cross-platform policy |

The desktop should work at 16:9 and 4:3, at 100%, 125%, 150% and 200% scaling, and with one or more displays. The right rail and dock must never cover the active window's essential controls.

## 3. Visual direction — warm editorial MORA

The current visual target is the user's newer warm boutique/editorial reference, reinforced by the linen-and-coral composition in the supplied PDF. It supersedes the older cold-blue preview and the older fixed black/white/yellow presentation for new MORA surfaces. The former palette may remain documented as a historical implementation profile; it is not to be mixed into the new default.

### Material language

- warm linen and ivory backgrounds;
- espresso and cocoa for structure, text and window framing;
- sand, champagne and taupe for raised surfaces;
- restrained clay/coral accents for selection and primary actions;
- burgundy reserved for destructive or critical states;
- soft diffuse lighting, matte surfaces and low visual noise;
- crisp foreground content; decoration stays behind controls;
- no neon glow, heavy glass blur, glossy gradients or large decorative overlays.

### Initial semantic tokens

The values below are the consolidated starting palette. Espresso and cocoa are the user's supplied palette anchors; the remaining values are implementation proposals to validate against the final reference and contrast tests.

| Role | Token | Value |
|---|---|---|
| Desktop canvas | linen | #F6F0E8 |
| Main surface | ivory | #FBF7F1 |
| Raised surface | sand | #EFE3D6 |
| Secondary raised surface | champagne | #E5D1BC |
| Main text | espresso | #2D211B |
| Secondary text | cocoa | #5C4539 |
| Muted text | taupe | #8B7668 |
| Primary accent | clay/coral | #E9A18B |
| Strong accent | deep clay | #B96F5D |
| Soft selected surface | blush | #F4D8CE |
| Dividers | warm line | #D9C9BA |
| Critical state | burgundy | #803F49 |
| Warning state | ochre | #A8793F |
| Success state | muted olive | #64765E |

A dark companion profile uses espresso/cocoa surfaces and warm ivory text; it must preserve the same semantic status colors and component geometry. Theme switching changes the surface profile, not the meaning of a status.

### Typography, icons and geometry

- Use local/system font fallbacks; the shell must not depend on remote font downloads or a CDN to render correctly.
- Use one typographic scale with clear title/body/metadata hierarchy. Avoid oversized editorial headings inside dense utility panels.
- Use one consistent icon family and semantic app glyphs. Icons must not be the only labels for unfamiliar or destructive actions.
- Use a consistent 4/8-point spacing rhythm, restrained corner radii and thin warm dividers.
- Keep focus rings visible in both themes. Normal text must meet at least 4.5:1 contrast; important body text should aim higher.
- Blur and translucency are optional enhancement only. Every panel must remain legible on an opaque fallback surface.

## 4. Workspaces and contexts are different

MORA retains two distinct concepts which earlier prototypes sometimes conflated:

**Four workspaces** represent saved desktop arrangements:

- home — everyday work and personal apps;
- studio — engineering, creative and production tools;
- play — games and the Illidia/GameCharager environment;
- system — diagnostics, settings, security and maintenance.

**Six contexts** determine which tools, objects and streams are relevant to the current task:

- general;
- engineering;
- audio;
- drivers;
- creative;
- release.

A workspace may contain a selected context, but the IDs are not interchangeable. Workspace switching changes the visible desktop arrangement; context switching changes the bounded set of relevant applications, objects and task streams. Neither operation grants access or privilege.

The target keyboard map is Alt+1 through Alt+4 for the four workspaces. Existing three-workspace shortcuts in earlier prototypes must be migrated with tests and without silently mapping a shortcut to a different workspace.

## 5. Application and tool catalogue

MORA Commons remains the single discovery surface. The shell rail contains a curated set of pinned items; the full catalogue is searchable and category-filtered. Applications are independent products and must not be renamed merely to prepend the DAK brand.

### Core first-party workspaces

| Application | Role |
|---|---|
| Cockos | Audio workspace |
| Kavun | Photo and image library |
| Ka-bon | Personal finance and expenses |
| Gloverty | User-authored automation and gestures |
| Po | Web/navigation workspace |
| Illidia | Game library and launch experience |
| Unify | Device and cross-device workspace |

### MORA system surfaces

- Sestem and SetupUP — system overview and first-run/profile setup.
- ORGze — organization and planning.
- Abriganza — files and file metadata.
- Olaab and Concrete Thump — multimedia/creative workspaces.
- Seu-Beu — privacy surface.
- Love-IL — journal.
- Poi and Poi-2 — notes and knowledge.
- Po-2 — navigation workspace.
- GameCharager — game organization and launch entry.
- EXEdotEXE / Bridge — PE/ELF inspection and compatibility entry point.
- Mora AI — bounded local intent preview; no claim of a privileged agent or cloud copilot.
- Sentinel — local preference/policy surface; not endpoint protection enforcement.
- Restore — shell preference backup/restore and the host snapshot functions exposed by the backend; not an OS image updater.
- Control — workspace and shell preferences; not a kernel scheduler or hardware control panel.
- Proof — bounded file hashing/provenance entry; a hash alone is not a signature or publisher identity.
- Continuity — local read-only observability dashboard with its declared loopback boundary.
- Mora Boost — gaming workbench entry; saved preferences are not live GPU/driver tuning.
- Legacy Desktop catalogue entry — migrate the visible product label to the DAK/MORA naming standard without deleting its compatibility ID prematurely.
- Mora Commons — application discovery, search, category filtering and favourites.

### MORA Commons foundational applications

Deskline, Nuvault, Daymark, Lexora, Voxera, Wayline, Sumora, Pixora, Nexcode, Mnemo, Calcora, Paceforge and Trailmark remain separate first-party local-first applications. The existing catalogue also contains specialist product concepts which must keep their own maturity status; a catalogue card does not make a native package.

### External developer workbenches

Reaper Studio, Pytyliki, OPlague and VentuSample are separate projects. MORA displays availability and opens only fixed, allowlisted entry points through the native launcher. It never executes a command string taken from an app manifest or from a browser request.

### Catalogue invariants

- Stable application IDs, versioned manifests and explicit runtime type.
- Explicit maturity: implemented, partial, specified, or planned; use the repository's canonical evidence labels when more precise.
- Every launch checks availability, supported platform and the trusted fixed entry point.
- Launch requests are user-confirmed and capability-scoped.
- Browser-only applications remain labeled as browser/local workspaces until native packaging and process integration exist.
- App data is namespaced per application. Export, delete, retention and privacy behavior are visible to the user.

## 6. Shell surfaces and behavior

### Start and command palette

Start opens the searchable launcher. Search covers application names, aliases, categories, commands, settings and workspace names. Results show what will happen and why a command is disabled.

The command palette is a companion for fast keyboard use, not a replacement for visible navigation or accessible menus. Arbitrary shell text is never executed.

### Window model

The user-facing model includes open, focus, move, resize, minimize, maximize/restore, close, group, snap, tile, hide-to-shelf and restore. The shell must preserve the state and links needed for recovery.

The host-native implementation may use host-managed top-level windows. The production DAK implementation requires compositor-owned surfaces and a trusted Window Manager. The Reaper window policy is authoritative for validation only; it does not itself move a window or allocate a surface.

### Dock and taskbar

- Pinned applications, active windows, minimized windows and system surfaces are visually grouped.
- The active window has a visible marker; minimized windows remain recoverable.
- Dock auto-hide is optional and has a clear edge-reveal behavior.
- Window groups and progress indicators require stable process/window identity and provider events.
- Closing or hiding a window uses an Undo-first recovery affordance where the operation is reversible.

### Orbit widgets

The three right-side widgets are context-sensitive, compact and dismissible:

1. **Context** — active workspace/context and quick switch.
2. **Focus** — focus profile/timer and next user-entered item.
3. **System summary** — only verified provider readings with timestamp, source and status.

No fabricated CPU, RAM, GPU, battery, network or disk readings. Missing or stale provider data is shown as unavailable/stale, not replaced with demo values. A decorative widget may display local notes or pinned links without pretending to be a system monitor.

### Notifications and quick settings

- Notification history is grouped by source and severity, bounded and locally readable.
- Quiet mode, focus timer and notification preferences are shell-local until a trusted service exists.
- Inline actions require an authenticated sender identity and an explicit action capability.
- Network, Bluetooth, brightness, audio, battery, power and device actions remain disabled/unavailable until their native providers are connected.
- Destructive power/session operations require a confirmation that names the action and its consequence.

### Files and local operations

The native shell backend already documents bounded directory listing/search, file metadata, user-confirmed snapshots/restore, clipboard vault, local notifications and PE inspection. MORA must distinguish those host functions from the browser's virtual/sample file tree. A browser file preview must never imply access to the real host filesystem.

File operations should use preview/commit, conflict explanation, atomic writes where applicable, and reversible operations backed by an operation journal. A toast disappearing is not a valid undo implementation.

## 7. Interaction, accessibility and responsiveness

The existing DAK Shell UX Standard v1 contains 55 requirements. They remain the acceptance ledger for the unified shell; this specification does not reduce that count. The main groups are:

- window management: snap preview, undo, shelf, scenario workspaces, focus dimming, monitor geometry, swap, pin, progress, groups, thumbnails;
- navigation: command palette, dock auto-hide, last-window switch, context actions, hot corners and mobile gestures;
- files: Quick Look, operation undo, contextual sorting, batch rename, tags, conflict handling, folder size, Drop Shelf, search facets and safe removable-media behavior;
- notifications: grouping, focus profiles, digest, inline actions, quiet during sharing, history, haptics, rate limits, Do Not Disturb, duplicate suppression and lock screen;
- settings: synonym search, category reset, live preview, reduced motion, high contrast, key/gesture remapping, diagnostics, power saver and actionable errors;
- account/workspace: progressive disclosure, secure profile switching and local settings backup.

### Accessibility invariants

- Full keyboard operation for all primary actions.
- Predictable Tab/Shift+Tab order, visible focus and documented keyboard behavior for menus, lists, trees, dialogs and windows.
- Text scaling, high contrast and reduced motion across all shell surfaces.
- Touch targets appropriate to the input mode; destructive actions separated from adjacent routine controls.
- Errors include cause, affected object and a safe next step.
- No color-only status or focus semantics.
- Preserve user work after validation errors, interrupted operations and recoverable failures.
- No dark patterns, deceptive toggles or fake urgency.

### Canonical keyboard map

| Shortcut | Action |
|---|---|
| Ctrl+K | Open command palette |
| Ctrl+Space | Open Start / app launcher |
| Ctrl+Tab | Window overview |
| Ctrl+Shift+N | Notification center |
| Ctrl+Alt+S | Quick settings |
| Alt+1 … Alt+4 | Switch workspace 1–4 |
| Escape | Close the top transient surface or cancel the current safe action |

Shortcuts must be checked for platform conflicts and be discoverable in settings. Where an earlier preview uses a different shortcut, the migration must be documented and regression-tested.

## 8. Architecture map

DAK OS
- MORA desktop session
  - Presentation: top system bar, Start/app rail, central workspace, Orbit widgets, window overview, notification center, quick settings, bottom dock/taskbar
  - Reaper policy: theme/appearance, window manager/snap, workspace/session, taskbar/notifications, desktop sandbox/native bridge, live-shell context/object/command contracts, cross-platform adaptive layout
  - Native user-space mechanisms: shell backend/local stores, filesystem/process/PE inspection adapters, notification/snapshot adapters, trusted launch and device providers
  - Kernel-owned services (gated): session supervisor/process identity, DABI64 IPC/capability broker, display discovery/input routing, software framebuffer/compositor, Window Manager/virtual workspaces, package/app lifecycle/sandbox, accessibility/power/notification/recovery

**Event flow:** input → versioned event envelope → caller/window identity check → Reaper policy validation → native service validates capability and parameters → transactional effect → result event → MORA updates the visible state.

A policy allow is not a grant. A UI optimistic state is not a confirmed system effect. The UI reports success only after the responsible service returns a confirmed result.

## 9. Existing implementation inventory

This inventory consolidates repository documentation and current source paths observed on the default branch. It is not a fresh build/test report.

| Area | Evidence documented or source present | Maturity boundary |
|---|---|---|
| Desktop preview | desktop/index.html, desktop/styles.css, desktop/shell-ux.css, desktop/shell-ux.js | Preview/client behavior; not a kernel desktop |
| Native Mora | Qt 6 Widgets host application and host-managed top-level windows are documented | Runs on the host OS; not a kernel-launched DAK session |
| Shell backend | Bounded file search, host diagnostics/process inventory, snapshots/restore, PE inspection, confirmed executable launch, preferences, manual clipboard vault, local notifications, allowlisted commands/macros, telemetry CSV import, tiling and saved audio/gamepad/workspace profiles are documented | Host-side functions; not kernel or driver enforcement |
| App catalogue | mora/apps.json and MORA Commons catalogue are documented | Catalogue presence is not package installation or native app availability |
| Reaper policy | Window, workspace, session, taskbar, notifications, theme, sandbox, bridge, live-shell and cross-platform UI contracts are documented | Deterministic policy only |
| UX feature ledger | 55 interaction requirements are specified with UI/BACKEND/POLICY/GATE labels | Many global behaviors still require trusted services |
| Gaming surface | Mora Boost / Gaming Center and the 133-function gaming programme are specified; preference panel is documented | Not a native gaming runtime or verified GPU tuning |
| AETHER-PULSE | Opt-in desktop/mobile performance coordination is architecturally specified | No shipped system daemon or release binaries |
| Kernel desktop | Stage 1 boot and early memory evidence exist | No process-backed desktop session, compositor, system input stack or kernel-launched MORA session |

### Repository path cleanup

The default-branch listing observed on 2026-12-07 contains desktop/index.html and its styles.css, shell-ux.css and shell-ux.js files. Several documents still point to mora/index.html or desktop/demo/index.html, which were not present at those paths in the inspected directory listing. Update links only after verifying the destination; do not leave a dead canonical launch link.

The current preview stylesheet imports fonts from Google Fonts. The final offline-first shell must not depend on remote fonts, remote CSS, a CDN or network access. Use local/system fallback typography or explicitly packaged licensed assets.

The current preview also uses a cold blue/cyan visual language. New MORA surfaces must migrate to the warm editorial tokens in section 3 without changing stable application IDs, session contracts or security boundaries.

## 10. Implementation phases and exit gates

### M0 — Consolidation and visual contract

- Adopt this document as the unified MORA shell specification.
- Resolve the canonical preview path and stale documentation links.
- Define and validate the warm editorial semantic tokens.
- Publish one app catalogue schema and one maturity vocabulary.
- Map every one of the 55 UX requirements to a test, implementation surface and native dependency.
- Remove contradictory visual declarations from new shell work; keep historical profiles clearly marked.

**Exit:** documentation links resolve; palette passes contrast review; catalogue and IDs are cross-validated; no capability is overstated.

### M1 — Unified preview parity

- Make the PDF composition the canonical desktop layout: top bar, left rail, central canvas, three Orbit surfaces, bottom dock.
- Connect Start, search, app catalogue, workspaces, contexts, window overview, notifications, quick settings and settings to one coherent navigation model.
- Implement consistent window/card states, Undo-first recovery and bounded preference import/export.
- Remove remote runtime dependencies and synthetic telemetry.
- Run keyboard, touch, high-DPI, localization, offline and reduced-motion checks.

**Exit:** every visible preview control has a working, honest action; no sample data looks like live telemetry; all preview assets run offline.

### M2 — Native host parity

- Bring the native host UI into visual and interaction parity with MORA.
- Use the reusable shell backend for bounded host operations; keep explicit confirmation for executable launch and restore.
- Bind each backend panel to the documented API and display real error/unsupported states.
- Preserve host-versus-kernel labels in the System and Diagnostics surfaces.

**Exit:** native shell smoke tests and focused backend tests pass on supported hosts; the host app never claims kernel ownership.

### M3 — Process/session and DABI64 bridge

- Implement the Reaper native runtime/required policy loading and DABI64 serializer/IPC endpoint.
- Add session supervisor, authenticated process/window identity, owner-bound window descriptors and a capability broker.
- Add crash-safe lifecycle events, bounded queues, explicit cancellation and transactional session restore.

**Exit:** isolated processes can own windows; unauthorized cross-process operations fail; ABI golden vectors and malformed-message tests pass.

### M4 — Display, input and compositor

- Implement display discovery, software framebuffer fallback, input routing, damage tracking, frame pacing, clipping, scaling and multi-display migration.
- Add compositor-owned surfaces and configure/ack lifecycle.
- Add GPU rendering behind a stable interface, with software fallback and device-loss recovery.
- Integrate text input, accessibility tree and reduced-motion behavior.

**Exit:** QEMU kernel-started MORA screenshots; headless surface/window tests; input ownership tests; measured frame-time P50/P95/P99 and idle resource results on named hardware.

### M5 — DAK-owned desktop session

- Boot directly into a user-owned MORA session.
- Connect signed packages, process supervision, sandbox/capabilities and the native app lifecycle.
- Connect trusted notifications, power, display, audio, input and update/recovery providers.
- Complete desktop/mobile consistency and a supported hardware matrix.

**Exit:** end-to-end kernel boot → user session → app launch → owned window → close/restart/recovery works without a host browser/window manager dependency.

## 11. Release acceptance checklist

- [ ] One authoritative MORA shell identity and one canonical app catalogue.
- [ ] The five PDF composition regions are represented and usable.
- [ ] Four workspaces and six contexts remain separately typed.
- [ ] Warm light/dark profiles use one semantic token system.
- [ ] All 55 UX requirements have traceable maturity and acceptance evidence.
- [ ] Keyboard, pointer, touch, screen scaling and reduced motion are tested.
- [ ] Undo restores real state and relationships, not just a toast.
- [ ] Every live widget reading has a source, timestamp and provider status.
- [ ] Browser preview, host-native shell and kernel shell are labeled honestly.
- [ ] App launch never executes manifest-provided commands.
- [ ] Policy validation is followed by native capability validation.
- [ ] Offline shell rendering has no remote font/CDN dependency.
- [ ] DABI64 IPC, compositor, process/session isolation and input ownership pass independent tests before kernel-desktop claims.
- [ ] CI evidence, tested commit and target hardware profile are recorded.

---

## 12. Source map

The following existing DAK sources are consolidated by this specification:

- [DAK Desktop](DAK_DESKTOP.md) — host-native shell, desktop policy and host-service boundary.
- [DAK Cross-Platform Shell Policy v1](DAK_CROSS_PLATFORM_SHELL_POLICY_V1.md) — shared desktop/mobile policy and adaptive layout.
- [DAK Shell UX Standard v1](DAK_SHELL_UX_STANDARD_V1.md) — the 55 interaction requirements and maturity labels.
- [Mora Amber Design System](MORA_AMBER_DESIGN_SYSTEM.md) — earlier warm material direction; use as historical/related input, not as a competing palette.
- [Mora Desktop](MORA_DESKTOP.md) — application/workspace model and native launch behavior.
- [Mora Interactive Workspace](MORA_INTERACTIVE_WORKSPACE.md) — launcher, workspaces, windows and local file/terminal preview.
- [Mora Live Shell](MORA_LIVE_SHELL.md) — context orchestrator, object inspector, chronograph, command bus and graph navigator.
- [Mora Shell](MORA_SHELL.md) — workspace, window and command-palette concepts; verify its legacy host-runtime assumptions before reuse.
- [Mora Commons](MORA_COMMONS.md) — application discovery and first-party product catalogue.
- [DAK Native Shell Backend](DAK_SHELL_BACKEND.md) — bounded host-side functionality and explicit non-claims.
- [Native Shell Design Transfer](NATIVE_SHELL_DESIGN_TRANSFER.md) — native window overview, notifications, quick settings and launcher.
- [Desktop Shell Architecture v1](DESKTOP_SHELL_ARCHITECTURE_V1.md) — Reaper policy modules, window contracts and kernel integration order.
- [Reaper-driven DAK Shell Roadmap](REAPER_DRIVEN_DAK_SHELL_ROADMAP.md) — DABI64, session, compositor and native shell phases.
- [Ergonomics and Interaction Standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) — normative accessibility and interaction principles.
- [Implementation Status](IMPLEMENTATION_STATUS.md) and [Implementation Roadmap](IMPLEMENTATION_ROADMAP.md) — current maturity and kernel/service gates.

**Final rule:** MORA is the user-facing desktop shell; DAK owns the OS; Reaper owns the language/toolchain. A consistent visual shell is necessary, but only verified native services make it a real DAK desktop session.


## 3A. Mora 2027 visual system — graphite, ivory and signal gold

**Current design profile:** `Mora 2027`, defined by `design-system/dak-mora-2027.json` and `design-system/dak-mora-2027.css`. This section supersedes section 3's earlier warm-editorial direction for current/new Mora shell surfaces. The earlier text remains a record of a previous design iteration and must not be blended into the current default.

- **Structure:** compact top status strip, left application rail, open central workspace, right contextual widgets where the viewport supports them, and grouped bottom dock/taskbar. App-launch categories progressively disclose subcategories rather than covering the canvas with one oversized menu.
- **Material:** matte graphite, charcoal and neutral hairlines. White/ivory is reserved for content and raised surfaces. Blur is progressive enhancement only; the default is solid and opaque. No neon outlines, pervasive glow or glass-heavy stacks.
- **Accent:** muted gold marks active selection, focus and primary action. Success, warning, danger and information remain semantic and labelled; they are not decorative brand colours.
- **Wallpapers:** twelve original 1920×1080 SVG scenes are listed in `desktop/wallpapers/wallpapers.v1.json`: orbital geometry, star-field survey, asteroid silhouettes, topographic contours, geometric monolith studies and navigation meshes. The new set contains no people, character art, third-party imagery or copied fictional glyph systems.
- **Cross-surface tokens:** browser desktop, DAK ANTHEM and native Qt host adapters use the shared token contract. The browser wallpaper picker accepts only catalogue IDs and stores the choice locally; the mobile PWA precaches its theme adapter and shared tokens.
- **Accessibility:** normal-text contrast at least 4.5:1, controls at least 3:1, interactive targets at least 44 px, visible keyboard focus, explicit state labels, reduced-motion and high-contrast enhancement.
- **Maturity:** this is a presentation update. It does not make the browser preview the native shell, does not grant host privileges, and does not claim the kernel-owned DAK compositor or system telemetry provider is complete.
