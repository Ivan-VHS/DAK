# Mora Everyday — DAK desktop shell v1

**Product:** DAK  
**Shell:** Mora  
**Native host:** Qt 6 / C++20 under `src/desktop-native/`  
**Status:** product/UX implementation specification. A host shell is not a kernel-owned graphical session.

## 1. Experience goal

Mora Everyday is the default DAK desktop for a person who wants to start using the computer immediately. The home screen presents familiar destinations, recent work and a few useful context widgets. Developer, creator, game, diagnostics and advanced system functions remain available through the same application catalog, but they do not crowd the default home.

The default home combines the strongest elements of Mora Classic, NXE Noir/White, WorkFlow Pro, Everyday Family, Minimal One, Orbit and the calm desktop work: one clear navigation anchor, one central task surface, a compact context rail and one dock.

## 2. Canonical layout

### Wide workstation

- **Top system bar:** DAK/Mora identity, current workspace, universal search, notification access, quick control, local time/date and session identity.
- **Left rail:** Home, Files, Applications and stable destinations. Pinned app shortcuts appear below a divider. The rail collapses to icon-only mode.
- **Central canvas:** page title, pinned applications, recent files, calendar/tasks and the currently selected content. It receives the majority of the available width.
- **Right Orbit rail:** current workspace, next task, calendar context and provider-backed system status. The rail can be hidden and resized independently.
- **Bottom dock/taskbar:** pinned apps, active windows, minimized windows, running/attention indicators and workspace switcher.

No panel overlaps essential app controls. Widgets can be hidden, reordered or disabled. Wallpaper never reduces foreground contrast.

### Medium and compact windows

- Medium: left rail collapses, Orbit becomes a context drawer, central app/content area remains.
- Compact: one primary surface at a time; command palette, launcher and inspector open as sheets/popovers.
- High display scale: reduce grid columns before shrinking text or target size.
- Multi-monitor: workspace, wallpaper and window placement remember display identity but recover safely if a display is removed.

## 3. Workspaces and profiles

The four stable workspace IDs remain:
- `home` — all ordinary apps, recent work and everyday widgets;
- `studio` — productivity, projects, media, Reaper, Pytyliki, OPlague and VentuSample;
- `play` — Illidia, game catalog and supported controller workflows;
- `system` — settings, security, devices, updates, recovery and diagnostics.

The 15 concept directions become optional visual/task profiles:

| Profile | Mora behavior |
|---|---|
| Mora Core | Default Home with pinned apps, recent files and daily widgets |
| NXE Noir | Dark/low-distraction palette and lower decoration density |
| NXE White | Light surface profile for reading and office work |
| WorkFlow Pro | Tasks, calendar, project/repository summaries and recent documents |
| Creative Studio | VentuSample, Kavun, CineForge and registered creative tools |
| GameZone | Illidia, game library and controller-oriented controls |
| Developer Core | Reaper, terminal, build/test and repository workbenches |
| Media Hub | Photos, videos and local media library |
| Everyday Family | Simple app labels, large shortcuts and optional family-safe profiles |
| Focus Zen | Quiet mode, limited notifications and one active work surface |
| Minimal One | Reduced widgets, effects and background activity |
| Mobile Sync | Opt-in continuity with Lanthem; never a phone UI stretched across desktop |
| Multi-Workspace | Workspace overview, window layout and session capsules |
| Accessibility | High contrast, large targets, text scale and simplified navigation |
| Aurora | Optional wallpaper/material profile with no essential information encoded in animation |

Profiles change composition and preferences; they do not create separate launchers, app registries or privilege models.

## 4. Daily-use content

Default Home should prioritize:
1. Files, Browser, Photos, Calendar and Settings.
2. Favorites selected by the user.
3. Recent files and recently used applications.
4. Tasks and calendar entries from connected local providers.
5. Weather, battery and system health only when a real provider is available.

A missing provider renders a quiet “Not connected” or “Unavailable” state with a route to setup. A demo value must be visibly identified as sample data and never appears as live telemetry.

## 5. Window and command behavior

Mora uses the existing native catalog and application launcher:
- Ctrl+K opens Command Deck.
- Ctrl+B toggles the workspace sidebar.
- Ctrl+J opens the bottom activity/output drawer.
- Alt+1 through Alt+4 select Home, Studio, Play and System.
- Escape closes the current transient surface and returns focus to the invoking control.
- Familiar window buttons and context menus remain available; the command palette is an additional path, not the only path.

Window manager owns geometry/focus/stacking. Mora owns presentation and user intent. Reaper policy validates typed requests; it does not move host windows or grant capabilities by itself.

## 6. Appearance profiles

The active Mora theme source remains `src/mora/theme.json`. The default Signal Modern DAK palette uses graphite, near-black, clear text and signal yellow. Optional profiles may provide:
- Noir: graphite/black, white text, signal-yellow selection;
- White: light neutral canvas, dark text, DAK yellow accent;
- Editorial: linen, ivory, espresso, cocoa, sand and restrained clay;
- Amber: warm dark surfaces and amber/gold;
- Focus: neutral surfaces, fewer decorative layers and no nonessential animation.

The source-of-truth semantic roles remain stable: page, surface, elevated, primary text, secondary text, muted, brand, on-brand, border, selection and focus. Status colors must remain independent of the brand accent.

No remote image/font dependency is permitted for first paint. Keep material depth to a small number of levels. Reduced motion overrides all profile animation.

## 7. Accessibility and responsive acceptance

- 44 × 44 logical px minimum target where layout permits; never shrink essential controls to fit.
- 4.5:1 minimum contrast target for ordinary text.
- 75–200% text/UI scale tested; high-contrast mode must preserve state labels and focus.
- Keyboard-only path reaches launcher, windows, workspaces, Orbit, dock, settings and notifications.
- Screen-reader labels and correct focus order are mandatory.
- Responsive test points: 1440, 1280, 1024, 820, 560 and 390 logical px.
- No essential content is clipped; panels scroll/reflow.
- Large logs and tables are bounded and virtualized/paged.
- Long-running tasks never block the Qt UI thread, audio/DSP thread or benchmark/diagnostic core.

## 8. Existing implementation anchors

Reuse rather than duplicate:
- `src/desktop-native/src/desktop_window.cpp` and `src/desktop-native/src/blackline_shell*.cpp`;
- `src/desktop-native/src/application_catalog.*` and `application_launcher.*`;
- `src/desktop-native/src/workspace_manager.*` and workspace capsule persistence;
- `src/desktop-native/src/command_palette*`, `control_center_dialog.*`, `notification_center.*`;
- `src/mora/theme.json`, Mora native theme adapters and the C11 layout contracts;
- the existing System Atlas, Mora Pulse, Chrono Vault and Attention Center models.

Do not add a second dock, second catalog, second workspace registry or another shell window.

## 9. Verification

Run the existing host-native shell checks from the repository root:

```sh
cmake -S src/desktop-native -B build/mora-everyday -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/mora-everyday --parallel
QT_QPA_PLATFORM=offscreen ctest --test-dir build/mora-everyday --output-on-failure
QT_QPA_PLATFORM=offscreen build/mora-everyday/dak-desktop --smoke-test --root "$PWD"
```

The exact target names and available Qt platform plugins depend on the configured host. Passing these tests verifies the Qt host shell only. Kernel-owned launch requires separate DAK compositor, input, session, process and QEMU evidence.
