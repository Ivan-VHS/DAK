# Mora Unified Desktop 2027

**Status:** Native shell enhancement in progress. The Qt host shell is executable; the kernel-owned compositor and DAK user session are separate maturity gates.

## Product direction

Mora combines the most useful decisions from the three 2027 desktop directions:

- **Industrial Mora:** strong black/graphite surfaces, precise yellow focus, confident system identity.
- **Mora Minimal:** calm spacing, clear hierarchy, restrained decoration and predictable navigation.
- **Mora Cyber:** visible system state, workspace context, quick controls and useful live activity.

The visual system uses black, graphite, white and DAK signal yellow. Translucency is an accent, never a dependency for contrast or readability. Motion is short, purposeful and disabled or reduced by the accessibility preference.

## Persistent screen structure

### Top system panel

The top panel is always available and has two predictable zones.

**Left:** DAK launcher, active application / current section, global search and application menu.

**Right:** workspace indicator, system status entry, network/audio/power indicators when real providers exist, notification entry, language, calendar and clock.

The top panel never displays fabricated battery, network, device or kernel values. An unavailable provider is presented as unavailable, not as a guessed state.

### Bottom dock and taskbar

The bottom panel combines a conventional taskbar with a pinned-app dock:

- fixed launcher and pinned system tools remain in stable positions;
- running windows appear as separate, labelled task buttons;
- active, minimized and background windows have distinct states;
- selecting a task button restores and raises its window; selecting the active window again minimizes it;
- each window belongs to one session-scoped workspace (DAK, DEV, AUDIO or GAMES);
- switching workspace hides the previous space's windows and restores the destination space's prior visible/minimized state;
- a window can be moved to another workspace from its task-button context menu;
- context actions can restore, minimize, maximize or close a window;
- the window menu supports minimize-all, restore-all, cascade and tile;
- Ctrl+Alt+Tab cycles through open Mora windows.

Pinned applications and running windows must never be conflated. An app can remain pinned while no window is open; multiple windows from one app remain distinguishable.

## Standard window behavior

Every managed window must support normal move, resize, focus, minimize, restore, maximize, close and sensible minimum dimensions. The compositor/window-system provider ultimately owns stacking, pointer focus, display outputs, input routing and frame presentation. A host-native Qt shell must not claim that these are kernel-owned DAK capabilities.

Window operations must preserve the application close lifecycle. Closing a task button sends the normal window close event so the application can ask to save or safely reject the close.

## Familiar workspace model

Default workspace profiles:

1. **Работа** — office, files, browser and communication.
2. **Разработка** — terminal, Reaper, Pytyliki and engineering tools.
3. **Медиа** — Kavun and creative applications; audio production remains owned by VentuSample.
4. **Игры** — Illidia and supported game launchers.

Workspace switching must not terminate applications. Window placement and the active workspace should be persisted separately from open document contents. The current taskbar window-to-workspace assignments are session-scoped and are not yet restored after Mora restarts. Until a DAK compositor/session provider is active, workspace profiles in the host shell remain local organization state and must be labelled accordingly.

## Core OS surfaces

| Surface | Required user outcome |
|---|---|
| Launcher | Find and open installed apps, pinned tools, recent items and system commands |
| Files | Navigate volumes and folders, tabs, search, preview, copy, move, rename, delete-to-trash and restore |
| Settings | Searchable categories, persistent preferences, device/display, accessibility, privacy and accounts |
| Quick settings | Real network, Bluetooth, audio, display brightness and power controls through capability-checked providers |
| Notifications | Grouped events, unread state, priority, history, clear and per-app preferences |
| Search | Unified results from app catalogue, local index, settings and explicitly permitted commands |
| Task manager | Process list, resource provenance, suspend/terminate policy and safe recovery |
| Session recovery | Restore workspaces and window geometry after clean restart; recover after a crash where providers permit |

No screen may invent a live provider result. Every external action must surface permission, unavailable, failure and recovery states.

## Accessibility and comfort rules

- Keyboard navigation and visible focus for every interactive control.
- Predictable shortcuts with no conflict with common OS shortcuts.
- Text scaling and display scaling without clipping.
- Reduced motion, high contrast and clear state indicators that do not rely on colour alone.
- Minimum hit targets appropriate for mouse, touch and high-DPI screens.
- Localized names and dates, consistent terminology and no icon-only critical actions.
- Tooltips explain ambiguous icons; labels remain visible for frequently used actions.
- Dialogs keep focus, return focus to their owner and respect unsaved-change prompts.
- Common actions are reachable from both the menu and keyboard.

## Current implementation boundaries

| Area | Evidence-based state |
|---|---|
| Qt 6 native Mora host shell | Implemented in source; native build and runtime verification are separate gates |
| Local settings and appearance profiles | Implemented as host-side settings |
| Local notifications | Implemented as host-side history/model |
| Local workspace profiles | Implemented with session-scoped window visibility and placement; not kernel virtual desktops |
| File workbench | Native host file operations exist; this does not prove a DAK kernel VFS session |
| Running-window taskbar | Added in this change; Qt top-level windows owned by the Mora process only, with session-scoped workspace assignment |
| Cascade / tile / minimize / restore | Added as host-window operations |
| DAK compositor and kernel-owned window manager | Not yet release-verified |
| DAK process/session lifecycle and native input/display providers | Integration gates remain |
| System quick controls | Must remain provider-gated; UI availability is not hardware capability |

The next native integration slice is a capability-checked DAK compositor/session provider, followed by process-backed surfaces, input routing, workspace ownership and crash-safe session restore. Until then, Mora remains a useful native host shell and must be described accurately.
