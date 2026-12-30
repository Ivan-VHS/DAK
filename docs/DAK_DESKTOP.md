# DAK / MORA — Native Desktop

**Product:** DAK  
**Desktop shell:** MORA  
**Native host UI:** Qt 6 Widgets / C++20  
**Implementation:** `desktop-native/`  
**Status:** implemented Qt host-preview shell plus strict Duck-owned Wayland session entry; DAK-kernel display/input providers and a kernel-owned interactive session remain pending.

MORA is the single desktop shell for Duck. Its host-preview build presents through the host OS; its Duck-native mode connects as a Qt Wayland client to the DAK compositor, opens full-screen and rejects X11/host-window fallback. The application catalogue, workspace selection and launch hand-off remain shell-owned in both modes. See [Mora ↔ Duck Native Graphics Session v1](MORA_DUCK_NATIVE_SESSION_V1.md) for the handoff contract and kernel promotion gates.

## Composition

The native desktop follows the supplied hand-drawn composition:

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

The native layout contract is checked by the `native-desktop-layout` CTest case using the offscreen Qt platform. The smoke/layout tests validate host UI construction; a real Windows window, DPI awareness and multi-monitor behavior require the separate qualification procedure in `docs/NATIVE_DESKTOP_QUALIFICATION.md`.

## Architecture boundary

The Qt desktop is a native **host application**. The host OS currently owns top-level window creation, focus and input routing. This implementation is not started by the DAK Stage 1 kernel and does not prove a kernel-owned compositor, user process model, syscall boundary, desktop IPC transport or target-OS driver stack.

The DAK kernel boot path, native contracts, Reaper policy, host-native MORA desktop and browser reference UI are separate layers. A successful host desktop build must never be presented as a completed kernel desktop session.

For backend API limits and safety guarantees, see [DAK Native Shell Backend](DAK_SHELL_BACKEND.md). For the consolidated product specification, see [MORA Shell Specification](DAK_MORA_SHELL_CONSOLIDATED_V1.md). For real-window/DPI qualification, see [Native Desktop Qualification](NATIVE_DESKTOP_QUALIFICATION.md).


## Reaper Studio integration

The `reaper-workbench` launcher now opens the actual `projects/reaper/reaper_desktop.py` Studio entry point with the local Python reference runtime. It is not routed to the C17 `--capabilities` diagnostic command anymore. The launcher is a fixed `python-script` manifest entry; `ApplicationLauncher` verifies the script and working directory remain inside the DAK package, selects the host Python interpreter and starts it with `QProcess` without a shell. Reaper Studio's existing native Tk desktop provides the project explorer, editor, diagnostics, run output, language services and debug tooling described in the [Reaper IDE guide](../projects/reaper/docs/REAPER_IDE.md).

These remain host OS services. The Reaper System Runtime and DABI64 codec now define distinct operations and capabilities for these features, and the in-memory queue has host tests, but DAK does not yet create a ring-3 desktop process or expose a kernel-attested desktop IPC endpoint. See [DAK Host Hardware Services v1](DAK_HOST_HARDWARE_V1.md) and [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md).


## MORA visual layer

The browser presentation is provided by desktop/mora-cinematic.css and
desktop/mora-cinematic.js. Its assets and semantic palette are defined by
desktop/wallpapers/wallpapers.v1.json and design-system/mora-visual-tokens.v1.json.
The 13 wallpapers are local SVG files; tools/mora-art/ supplies the offline
preview gallery, safe-area checks, SVG validator and template.

The MORA canvas is a presentation layer over the existing browser app shell.
It must continue to route app launches through the established application
catalog and must not infer kernel compositor, virtual desktop, process, or
hardware telemetry capabilities from browser-only state.


### Native workspace UI addendum

The implementation details for the refreshed high-DPI, 16:9-first Qt desktop
are maintained in [DAK Native Workspace UI v1](DAK_NATIVE_WORKSPACE_UI_V1.md).


## Duck-native graphics session

The Qt shell accepts `--duck-native-session` only when a trusted session supervisor supplies a valid `dak.native-session.v1` handoff. The entry path forces `QT_QPA_PLATFORM=wayland`, requires the named private Wayland socket and Duck-owned display/input/compositor providers, and rejects any inherited X11 display or host-fallback flag. The shell opens as a full-screen Wayland surface; it does not ask the host window manager to position, decorate or maximize it.

Use `--duck-session-check` to validate the session handoff without creating a GUI. The older X11 session supervisor remains a host-preview compatibility path and is not the Duck-native session manager.

This is an integration boundary, not a claim that Stage 1 already has an interactive session. The current compositor uses wlroots/Linux backends; DAK-native output/input drivers, process services and the final Duck backend remain implementation gates.
