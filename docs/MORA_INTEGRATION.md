# Mora native desktop

Mora is DuckOS's native user-space desktop application and application launcher. Its primary GUI is **PySide6 / Qt 6 Widgets** and it starts with `duckos mora gui` or `duckos-mora`.

DuckOS is the operating-system project; Mora is its unified desktop shell. Mora now ships a Qt 6 Widgets host-native application with real top-level host windows, plus the previous browser shell retained as a reference preview. Neither surface is yet launched by the Stage 1 DuckOS kernel, and the host-native adapter is not the future kernel-owned compositor.

Mora follows the fixed DuckOS black/white/yellow visual identity: deep black structural surfaces, white content, graphite depth and a single yellow accent for selection, focus and primary actions. The Figma composition uses a radial workspace, restrained vertical folds, glass-like surfaces, a compact top status area, left navigation, application catalogue and bottom dock. The canonical semantic tokens live in mora/theme.json; the palette is not user-switchable.

This does not make Mora the DuckOS compositor. The production compositor, window manager, virtual workspaces, system notification service, process manager and kernel-enforced capability broker remain separate system components. Mora does not claim to boot DuckOS or replace the host desktop.

## Native interaction and materials

- App panels are independent, non-modal top-level Qt windows. The host window manager owns dragging, resize, minimize, maximize, activation and z-order; Mora re-activates an existing panel instead of opening duplicates. Window content is bounded to the active screen, and a failed panel build is reported inside its own window.
- All range controls should use the shared `MoraSlider` from `duckos.mora.controls`. It combines a draggable Qt slider with an exact numeric field, bounded values, wheel movement, coarse arrow steps and Shift-modified fine steps. Numeric output reserves a fixed width to avoid layout jitter.
- The shared surface material uses a high-opacity translucent fill and a thin border. An opaque surface is declared first as the rendering fallback. Cross-platform backdrop blur is not claimed: Qt Widgets does not provide a consistent native blur-behind-window API across supported compositors, so the UI remains legible without it.
- Interface scale is a persisted user preference from 80% through 140%; it previews live and is normalized when loaded. Intent input accepts the supported Russian and Ukrainian phrases. Enter prepares a preview; applying it still requires explicit approval.

## Included native surfaces

- PySide6 launcher with search, category filtering, responsive app cards and dedicated app dialogs.
- One black, white and yellow Duck palette, with shared JSON design tokens.
- Local shell preferences for focus mode, reduced motion, density and a user-selected profile.
- Bounded intent preview with explicit approval. Only allowlisted local actions are supported.
- Sentinel preference switches. These are local profile values, not device or process permissions.
- Restore export/import of normalized Mora preferences only, not an OS updater or partition rollback system.
- Proof SHA-256 for a selected regular local file, with a 512 MiB size limit.
- Bridge / EXEdotEXE read-only PE and ELF inspection; selected targets are never executed.
- Mora Commons search from packaged JSON data.
- Duck Desktop and Reaper Studio process entry points.
- Native launcher integration for Reaper, Pytyliki, OPlague and VentuSample. The launcher checks platform, checkout and build availability and opens only allowlisted entries in separate user-space processes.

## Optional toolkit adapters

The primary desktop dependency is installed separately:

```sh
python -m pip install '.[native-ui]'
duckos mora gui
```

Optional capabilities are isolated behind extras and entry points:

| Extra | Command | Function |
|---|---|---|
| Desktop | Clock, status bar, home workspace, application catalogue and dock | Qt 6 Widgets host-native shell; browser preview retained separately |
| App windows | Focus, move, close, title, host input and native window decoration | Separate top-level Qt windows managed by the host OS; not a DuckOS kernel window manager |
| Mora AI | Parse safe local intents, preview plan, request approval | Browser preview only; native agent and approval broker not connected |
| Sentinel | Show and store capability preferences | Browser preview only; no native process enforcement |
| Restore | Save/restore shell settings and preview an update sequence | Browser preview only; no OS image update/rollback |
| Bridge | Inspect PE/ELF file headers and architecture | Browser preview only; no executable loading |
| Control | Persist focus, motion and resource-profile choices | Browser preview only; no kernel/device scheduler |
| Proof | Calculate local SHA-256 | Browser preview only; no signer or C2PA verification |
| Mora Boost | Link to OPlague gaming performance workbench | Browser catalog only; host telemetry and reversible power sessions run in OPlague, not in the page |
| Газета | Search topic-based news, display source metadata and save article bookmarks | Browser fetch to GDELT DOC 2.0; no native service, editorial verification or synchronized account |

The seven original apps remain: Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify. Газета is an eighth core launcher app. Mora Boost is an additional system tool that opens the native OPlague gaming workbench; it does not make the browser a privileged driver or telemetry service.

The browser reference preview also contains 13 extended first-party app concepts: Sestem, SetupUP, ORGze, Abriganza, Olaab, Concrete Thump, Seu-Beu, Love-IL, Poi, Poi-2, Po-2, GameCharager and EXEdotEXE. Their initial roles are working interpretations because the names were supplied without briefs. Those panels provide bounded browser interactions and do not claim native service implementations. The Qt shell currently integrates only the native Poi, Abriganza and illustrative VentuSample panels; other catalogue entries open descriptive placeholder windows.

## Run and validate

### Host-native Mora

Build with Qt 6 Widgets using the root CMake target.

Linux:
```sh
cmake -S . -B build/mora-native -DCMAKE_BUILD_TYPE=Release -DDUCKOS_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --target duckos_mora_native --parallel
./build/mora-native/duckos_mora_native
```

Windows (Qt 6 Widgets and its CMake package configured):
```powershell
cmake -S . -B build/mora-native -A x64 -DDUCKOS_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --config Release --target duckos_mora_native
.\build\mora-native\Release\duckos_mora_native.exe
```

The native host app reads mora/apps.json and does not execute manifest commands. Poi drafts use host-local QSettings; Abriganza only lists metadata after the user explicitly selects a folder; the VentuSample waveform is a visual sample, not an audio engine. Other catalogue entries open descriptive placeholder windows until their native applications are integrated.

### Browser reference preview

Open mora/index.html directly or use the existing local run script. Browser-specific AI, intent, recovery and compatibility panels remain reference-preview capabilities; they do not become host-native system services.

Run npm test with Node.js 22 or newer. These contract tests validate the browser preview and shared catalogue/policy contracts; the native Qt build and window lifecycle are validated by the dedicated Mora native desktop CI workflow.

The portable Linux release includes scripts/run-duck-desktop.sh. Windows users can use the DuckOS-Native-Desktop-Windows-x64 workflow artifact and start it with scripts/run-duck-desktop.ps1.

The legacy browser shell is still tested separately with npm test (Node.js 18+). Those tests validate the browser reference surface only; the native desktop has its own CMake/CTest and Windows/Linux build gates.

The Sentinel panel does not enforce device access or process capabilities. The Bridge panel inspects file structure and does not launch targets. Proof calculates SHA-256 and does not establish publisher identity, signing trust or content provenance. Native FFI is restricted to reviewed function signatures and validated handles.

## Build and validation

Python 3.10+ is required. PySide6 wheels are installed with the `native-ui` extra. On CI, the Qt desktop is smoke-tested with the offscreen Qt platform plugin.

```sh
python -m pip install -e '.[native-ui]'
QT_QPA_PLATFORM=offscreen python -m unittest discover -s tests -p 'test_mora_qt.py' -v
python -m unittest discover -s tests -v
```

## Maturity

- **Implemented:** native Mora Qt shell, launcher, settings and documented local panels.
- **Partial:** bounded diagnostic and platform-adapter entry points.
- **Specified:** product concepts and optional toolkit adapters that have not been installed or implemented as app services.
- **Planned:** compositor, boot shell, native window manager, process manager, notifications, capability broker and per-application native services.

The future DuckOS-native design must use deny-by-default capabilities, short-lived grants, per-app identity, path and device scoping, revocation, resource limits and audit events. The current Qt host application does not start external applications or enforce a DuckOS sandbox; apps must run inside a real process/capability boundary before any UI can be represented as an enforcement surface.

## Recovery and atomic updates

Restore can save and restore the normalized Mora preference object using a versioned local snapshot. It does not back up user files, packages, boot metadata or OS partitions.

The future updater should download signed metadata, verify the complete payload, stage an inactive system slot, check capacity and compatibility, run health tests, switch boot selection atomically and preserve the previous slot until first boot is accepted. Recovery must work when an update is interrupted. This flow is currently displayed as an architecture preview only.

## Compatibility boundary

Bridge reads a user-selected local file and inspects PE or ELF headers without executing it or uploading it. Detecting an x86/x64/ARM64 machine value is not evidence that the corresponding ABI or graphics stack can run.

A native compatibility environment still needs PE loading, Win32/NT services, process and memory mapping, API translation, DirectX/Vulkan/OpenGL support, audio, input, prefixes, launchers and a clear anti-cheat compatibility policy. Anti-cheat bypass is not part of this design.

## Provenance

Proof computes SHA-256 through Web Crypto when available. A digest can identify a file for comparison; it does not establish authorship, signer trust, edit history or C2PA provenance. Those require manifest parsing, signature verification, trusted certificate policy and explicit failure reporting.

The Mora shell publishes a web manifest for installation in supported browsers.

The Mora shell publishes a web manifest for installation in supported browsers. Its service worker is limited to the `mora/` directory, precaches only the shell HTML, CSS, JavaScript (including `news.js` and `news-core.js`), catalogue, policy and icon files, and removes only obsolete caches with the `mora-shell-` prefix. It does not clear other applications' caches or cache cross-origin requests.

The shared palette and design constraints are defined by [Mora Design System](../MORA_DESIGN_SYSTEM.md) and [mora/theme.json](../mora/theme.json). The browser preview normalizes legacy theme preferences to the single Duck palette; the host-native Qt adapter uses the same semantic color roles.

## Responsive workspace and accessibility

The browser preview supports a responsive layout and reduced-motion preference. The host-native Qt shell uses host-native keyboard focus, pointer input, window decorations and DPI handling. Its current workspace is a single host window with independently managed app windows; DuckOS-native virtual workspaces, compositor-level display migration, XR, voice/gesture input, high-contrast profiles, VRR and hardware resource scheduling require dedicated kernel/user-session services and platform accessibility testing.

## Data handling

Browser-preview demo content remains explicitly fictional. Browser-preview settings use its bounded local store; native shell geometry and Poi drafts use host-local QSettings. Abriganza reads only metadata for a directory the user explicitly selects. The shell does not upload selected files or execute them.

The local browser profile can be removed by clearing site data. The snapshot is a copy of Mora preferences only and should not be called a system restore point.

## External application integration

The Qt host-native Mora shell now has explicit launch actions for the four pinned ecosystem workbenches. These are host-process handoffs, not DuckOS kernel processes:

| Workbench | Native host launch path | Availability boundary |
|---|---|---|
| Reaper | **python -m reaper.desktop** from **projects/reaper** | Requires a locally installed Python interpreter and the pinned Reaper source |
| Pytyliki | **pytyliki-gui.exe** | Windows-only upstream GUI; Mora does not present the C11 CLI as a desktop window |
| OPlague | **projects/oplague/oplague_app.py** through the local Python interpreter | Requires Python and Tk; inspection remains read-only |
| VentuSample | Existing **VentuSample** Qt executable | Requires a prebuilt host executable; audio remains offline-first |

The launcher uses a fixed application-ID allowlist. It discovers the DuckOS root from the federation markers, resolves only hard-coded relative targets beneath that root, rejects symlinks and paths escaping the checkout, and starts programs with QProcess::startDetached plus an explicit argument list. It never interprets mora/apps.json panel strings or arbitrary manifest commands as executable instructions. Every launch requires a confirmation click; no project is built, installed or started automatically.

For Reaper and OPlague, Mora detects an available python3, python, or Windows py -3 command. It does not install the interpreter, install project dependencies or verify the interpreter's minor version; use the upstream supported-version requirements. Pytyliki and VentuSample launch only when their expected native executable is already present. A missing build is reported as unavailable instead of being silently compiled.

This bridge runs applications on the host operating system. It does not provide DuckOS process creation, syscall enforcement, capability isolation, a service manager, a package manager or kernel-level sandboxing. The separate manifest contract below remains the path for future signed, versioned app packages:

External projects may publish **integrations/mora/manifest.json** using **mora/app-manifest.schema.json**. A manifest describes metadata; it does not install an app, confer trust or grant capabilities. A production package manager and launcher must still verify publisher identity, signatures, requested capabilities, installation roots, updates and rollback.

## Maturity vocabulary

- **Implemented:** exercised by this repository's code within the browser shell.
- **Partial:** a bounded part works, but the complete service is absent.
- **Specified:** the contract and policy are documented but not enforced.
- **Planned:** implementation is not present.
- **Verified:** reserved for a feature with repeatable tests and evidence at the layer being claimed.

Never promote a feature to native/verified status because its UI panel exists.


## Duck Foundry integration

The native Foundry workbench is available through the command duckos foundry gui and machine-readable audit/runbook commands. It reuses the existing Duck Desktop, hardware inventory and DuckBridge collectors rather than creating competing providers. The browser panel is informational and does not read system sensors or launch a host process. Reports stay local and are exported only after explicit user selection. See [Duck Foundry](FOUNDRY.md).

## Duck Desktop integration

Mora exposes Duck Desktop as a system tool, but the browser panel is informational. It gives the user the `duckos desktop gui` launch command and does not request browser access to local directories or claim to manage host processes. The native utility is installed with the DuckOS Python package and owns desktop auditing, safe Inbox moves and reversible current-user startup operations.

Its boundaries and CLI are documented in [Duck Desktop optimization](DESKTOP_OPTIMIZATION.md). It does not replace the native compositor, window manager or system service manager.


## Red Sparrow creative workspace

The first-party **Red Sparrow / 赤雀** workspace is a creative production panel inside Mora, not a second desktop shell. It keeps the DuckOS black/white/yellow system identity; restrained crimson and emerald motifs are scoped to this application's own window. The panel covers screen Wuxia, stage-safe choreography, Emerald Nightmare visual language and UK Grime rhythm references. It is a fictional creative workspace, not a historical martial-arts school or a real combat manual.

The workspace is registered in `mora/apps.json`, launched through the existing Mora window manager and included in the scoped service-worker cache. The internal app identifier is `red-sparrow`. Creative notes use the local document store: IndexedDB is preferred, with a bounded localStorage fallback. No network upload or cross-device synchronization is implemented.

## Separate locale profile

Control supports a persistent `ru-RU` / `zh-CN` locale selection under `duckos.mora.locale.v1`. The Simplified Chinese profile uses Mandarin-oriented UI wording and the `zh-CN` locale for date/time formatting. It is a presentation preference: it does not rename repositories, translate source code or change Reaper/compiler contracts. The desktop chrome, Control panel and Red Sparrow workspace are localized; legacy application panels are not yet fully translated and this capability remains partial.

## Local-first document storage

`mora/local-store.js` provides an IndexedDB-first document API with bounded identifiers and 256 KiB JSON payloads, plus a localStorage fallback for restricted browser contexts. It is a local document store, not a sync engine. CRDT replication, multi-device conflict resolution, native SQLite integration and background synchronization remain unimplemented until a concrete multi-writer requirement and versioned conflict contract exist.


## Federated native workbenches

The release edition adds four first-party workbench panels to the Mora system-app grid:

- **Reaper** — native C17 CLI/FFI tools and the language toolchain.
- **Pytyliki** — C11 compute and host-inspection utilities.
- **OPlague** — read-only device/driver evidence workbench.
- **VentuSample** — C++20 audio/DSP workbench, with Qt 6 desktop when built.

Each panel links to its local source README and lists reproducible build/test commands. These are host user-space applications. Mora does not invoke their commands, load binaries or grant them device access. See [the release edition](RELEASE_EDITION.md) and [the workbench manifest](../federation/mora-workbenches.v1.json).


## Native shell panels — design transfer

The Qt host-native adapter now maps the four Duck Shell Figma surfaces into native panels: window overview, local notification center, quick settings and the application launcher. Their entry points, local data contracts, keyboard shortcuts, build verification and maturity boundaries are recorded in [Native Shell Design Transfer](NATIVE_SHELL_DESIGN_TRANSFER.md).

These panels operate only on existing host-native Mora windows and the local application catalogue. The quick-settings panel persists Mora quiet mode; hardware and host-service controls remain unavailable rather than simulated. This work does not implement the kernel compositor, native DuckOS process sessions, DABI64/IPC, virtual workspaces or capability enforcement.


## Imperial Noir & Glass material language

The supplied [Figma material library](https://www.figma.com/design/RWjphsEdITgECaS8G31o9H/Untitled?node-id=0-1) is used as a geometry and lighting reference, not as a set of finished app screens. Mora adapts its light folds, glass rings, dune curves, radial fields and overlapping geometric forms to the desktop backdrop, app tiles, overview cards, launcher, notification feed and quick settings.

All shell variants use the same semantic tokens from `mora/theme.json`: canvas `#050505`, shell `#070707`, charcoal surfaces and gold `#FFD700`. Copper and amber lighting in the Figma source is recoloured as a subtle gold reflection; it does not become a second accent. Status roles are green, red and blue for success, danger and information. Browser backdrop filtering is progressive enhancement; native Qt surfaces use translucent widget fills and painted edge highlights.

The native panel interactions remain unchanged: window overview activates or closes existing Mora windows; notifications show the local bounded event history; quick settings persists Mora-only quiet mode and reports unavailable host services honestly; the launcher searches the local catalogue. See [Mora Design System](../MORA_DESIGN_SYSTEM.md), [Native Shell Design Transfer](NATIVE_SHELL_DESIGN_TRANSFER.md) and [Material Language Transfer](MATERIAL_LANGUAGE_TRANSFER.md) for the mapping and implementation boundaries.
