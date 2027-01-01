# DAK / MORA — Native Desktop

**Project:** Ivan-VHS/DAK  
**Architecture and engineering direction:** Ivan-VHS  
**DAK policy language:** Reaper  
**Native host UI adapter:** Qt 6 Widgets / C++17  
**Browser demo:** `desktop/demo/index.html`

MORA is the native desktop shell for DAK. It owns the host desktop presentation, the application catalogue, workspace selection and the launch hand-off to bounded native panels and allowlisted application processes.

DAK Desktop contains three separately verified layers:

1. **Native host desktop.** The Qt 6 application creates separate top-level windows, uses the host OS window manager for focus and input routing, and persists local shell preferences. It is a native application on the host OS, not a kernel-launched DAK session.
2. **Reaper policy layer.** `DAK/ui/shell_policy.rpr` validates workspace IDs, density profiles, window modes/actions, user-session scope, geometry, window counts, focus targets and versioned session snapshots. It does not allocate kernel surfaces, route hardware input or enforce process isolation.
3. **HTML demo.** `desktop/demo/index.html` is a dependency-free interactive visual reference. It offers navigation, app discovery, movable demo windows, local notes and workspace presets. It does not run host commands, install packages, open arbitrary filesystem paths or launch processes. Resource/device values are labelled demo data.

1. **Top system bar** — DAK Start, MORA identity, workspace selector, global app search, notification entry, quick settings and live local clock.
2. **Left app rail** — a compact two-column grid of up to eight workspace-specific shortcuts. Tiles resolve stable IDs from the canonical application catalogue.
3. **Central workspace** — a quiet working canvas with a contextual greeting and direct entry points into common tasks.
4. **Right Orbit rail** — app-catalogue summary, category distribution, quick-start actions and a clear session/runtime status.
5. **Bottom dock** — Start, pinned first-party apps and a live display/Continuum status line.

The composition adapts its pinned app set to four independent workspaces:

| Workspace | Purpose | Shortcut |
|---|---|---|
| Home | Everyday apps and personal workspace | `Alt+1` |
| Studio | Reaper, VentuSample and engineering tools | `Alt+2` |
| Play | Illidia, GameCharager and gaming tools | `Alt+3` |
| System | Settings, security, recovery and diagnostics | `Alt+4` |

The selected workspace is persisted in the user's Qt settings. Workspace switching changes the visible shortcut arrangement; it does not grant privileges or change the active security context.

## Native interactions

- **Start / app catalogue:** searchable native dialog with category filters, catalogue descriptions and explicit maturity states.
- **Global search:** enter an app name or description and open the matching catalogue results.
- **Pinned shortcuts and dock:** launch the selected built-in native panel or a configured external workbench.
- **Quick settings:** displays the host display resolution, DPI and detected display count; provides full-screen and SetupUP entry points.
- **Notifications:** presents the local notification entry point. It does not invent events; application-to-shell event forwarding is required before system notifications can appear here.
- **Clock:** updates from the host system clock.
- **Keyboard:** `Ctrl+K` or `Ctrl+Space` opens Start; `F11` toggles full-screen; `Ctrl+Q` quits the host desktop.

The right-side catalogue bars count real entries in the loaded application catalogue. Display details are read from the active Qt screen. CPU and memory are displayed only when a provider has published those fields into the Continuum snapshot.

## Application and process boundaries

The shell consumes `mora/apps.json`, `catalogs/preinstalled-applications.v1.json`, `catalogs/native-launchers.v1.json` and the workbench federation catalogue through the existing `ApplicationCatalog`.

Built-in native actions are routed to `NativeApps`. External processes are launched through `ApplicationLauncher`, which resolves the configured executable and working directory within the DAK package and uses a fixed program/argument list through `QProcess`. The shell does not interpret arbitrary command strings or run a shell to launch applications.

Catalogue presence is not treated as proof that a complete application is implemented. The UI distinguishes built-in native panels, configured launchable processes and entries that remain specifications or prototypes.

## Visual system

MORA uses a warm editorial palette:

| Role | Token | Value |
|---|---|---|
| Desktop canvas | Linen | `#F6F0E8` |
| Main surface | Ivory | `#FBF7F1` |
| Raised surface | Sand | `#EFE3D6` |
| Secondary raised surface | Champagne | `#E5D1BC` |
| Main text | Espresso | `#2D211B` |
| Secondary text | Cocoa | `#5C4539` |
| Muted text | Taupe | `#8B7668` |
| Primary accent | Deep clay | `#B96F5D` |
| Soft selection | Blush | `#F4D8CE` |
| Divider | Warm line | `#D9C9BA` |
| Success | Muted olive | `#64765E` |

The implementation uses local Qt widgets and system fonts. It does not require a browser engine, WebView, CDN or remote font download.

## Build and verify

Requirements: CMake 3.21+, C++20 compiler and Qt 6.4+ Widgets.

Linux:

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel 2
ctest --test-dir build/desktop --output-on-failure
./build/desktop/duckos-desktop --root "$PWD"
```

Windows (Visual Studio 2022 x64):

```powershell
cmake -S desktop-native -B build/desktop -A x64 -DBUILD_TESTING=ON
cmake --build build/desktop --config Release --parallel
ctest --test-dir build/desktop -C Release --output-on-failure
.\build\desktop\Release\duckos-desktop.exe --root $PWD
```

## Run the HTML demo

## Architecture boundary

The Qt desktop is a native **host application**. The host OS currently owns top-level window creation, focus and input routing. This implementation is not started by the DAK Stage 1 kernel and does not prove a kernel-owned compositor, user process model, syscall boundary, desktop IPC transport or target-OS driver stack.

## Reaper contracts

The Reaper policy is imported by `contract_tests.rpr` and exercised by tree-walk and VM CI jobs. It rejects unknown workspaces/profiles/actions, privileged machine scope, invalid window geometry, excess windows and invalid session snapshots.

## Authoring and design standard

This work applies the Ivan-VHS engineering style: explicit contracts, bounded inputs, deterministic policy functions, readable `craft` names, narrow responsibilities and evidence-based maturity claims. The interface uses Imperial Noir & Glass: near-black surfaces, restrained warm gold, monochrome typography, thin borders and reduced-motion support.

**Architecture and engineering credit: Ivan-VHS.** Toolkit and peer-project licenses remain separate and must be respected.
