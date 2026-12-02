# Mora native desktop

Mora is DuckOS's native user-space desktop application and application launcher. Its primary GUI is **PySide6 / Qt 6 Widgets** and it starts with `duckos mora gui` or `duckos-mora`.

DuckOS is the operating-system project. Mora is the visual identity and application catalogue. The default supported host desktop is now the standalone C++20/Qt 6 Widgets target in desktop-native/: real operating-system windows and controls, with no browser engine or WebView. The older HTML/CSS/JavaScript Mora shell remains available as a prototype/reference and regression surface; it is not the native desktop and is no longer the default native launch path.

Mora uses the fixed DuckOS black/white/yellow visual identity: near-black structural surfaces, white content and one duck-yellow accent. Its deep radial workspace and restrained vertical fold rhythm use tonal black and graphite with yellow edge light; they do not introduce Amber, Light or Dark palette variants. The compact dock and existing application IDs remain stable.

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
| Desktop | Clock, status bar, app launcher, widgets and dock | Browser-hosted |
| App windows | Focus, move, close, running state and Escape handling | DOM window manager |
| Mora AI | Parse safe local intents, preview plan, request approval | Allowlisted rules, no model or shell |
| Sentinel | Show and store capability preferences | No native process enforcement |
| Restore | Save/restore shell settings and preview an update sequence | No OS image update/rollback |
| Bridge | Inspect PE/ELF file headers and architecture | No executable loading |
| Control | Persist focus, motion and resource-profile choices | No kernel/device scheduler |
| Proof | Calculate local SHA-256 | No signer or C2PA verification |
| Mora Boost | Link to OPlague gaming performance workbench | Browser catalog only; host telemetry and reversible power sessions run in OPlague, not in the page |
| Газета | Search topic-based news, display source metadata and save article bookmarks | Browser fetch to GDELT DOC 2.0; no native service, editorial verification or synchronized account |

The seven original apps remain: Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify. Газета is an eighth core launcher app. Mora Boost is an additional system tool that opens the native OPlague gaming workbench; it does not make the browser a privileged driver or telemetry service.

```sh
python -m pip install '.[native-ui,terminal-ui,plots]'
python -m pip install '.[gpu-tools]'
python -m pip install '.[windows-native]'  # Windows
python -m pip install '.[macos-native]'    # macOS
```

## Газета news feed

Газета is a separate newspaper-style app in the Mora launcher and dock. It requests GDELT DOC 2.0 JSON ArtList results for six sections (Ukraine, Dnipro, World, Technology, Economy and Science), limits results to the last 24 hours, accepts a bounded free-text query, and opens only validated HTTPS publisher links. GDELT documents JSON output, browser CORS support and search across 65 translated source languages ([GDELT DOC 2.0 API](https://blog.gdeltproject.org/gdelt-doc-2-0-api-debuts/)).

The app fetches on open, section change, search or explicit refresh; it applies a 5.5-second client request interval and a 15-second timeout. It retains up to eight recent result sets and 100 article bookmarks in namespaced `localStorage`. It does not scrape full article bodies, assert source credibility, fact-check claims or synchronize user data. An external GDELT request reveals the selected query and ordinary connection metadata to that provider.

The native DAK `dak.news-feed.v1` service is only proposed in the design catalog. The implemented feature is the Mora browser app and its local state; no native provider or operating-system feed daemon is claimed. Full provider, privacy and validation details are in [the Газета implementation note](NEWS_FEED.md).

## Versioned application categories

Mora reads seven architectural categories from `mora/categories.v1.json` and application entries from `mora/apps.json`. The application registry is versioned as **1.5.0**; every built-in app and federated workbench has one canonical `category`, its original product/domain label is retained in `domain`, and `required_capabilities` is explicit. The JSON contracts are described by `schemas/mora-categories.v1.schema.json` and `schemas/mora-application-manifest.v1.schema.json`.

The category groups are **System Core**, **Security & Contracts**, **Development & Federation**, **Mora Desktop Shell**, **Media & Processing**, **Network & Communication** and **Utilities**. Mora builds the launcher groups and category filters from those local manifests at startup. Unknown categories, duplicate IDs, missing launcher tiles and capability mismatches stop the registry from being applied; the previous static launcher remains as a fallback.

System Core and Security & Contracts are privileged categories. Their manifests require `duckos.system.core.inspect` and `duckos.security.contracts.audit` respectively. The new Reaper policy in `duckos/security/app_registry.rpr` rejects native admission when the manifest is invalid, the category is unknown, or any category/application grant is missing. An allow result is **policy-only** and never starts a process or substitutes for kernel validation.

**Stage 1 boundary:** the native capability broker, syscall enforcement, process manager and native Mora launcher are not yet implemented. Consequently privileged native launches remain unavailable even when a category is visible. Existing Mora tiles open only local browser panels; those panels do not receive kernel privileges, native process access or real device telemetry. Network, audio, drivers, storage and other native services remain separate implementation milestones.

## Run and validate

Build and run the native desktop with CMake 3.21+, a C++20 compiler and Qt 6.4+ Widgets:

    cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/desktop --parallel 2
    ctest --test-dir build/desktop --output-on-failure
    ./build/desktop/duckos-desktop --root "$PWD"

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

The native design must use deny-by-default capabilities, short-lived grants, per-app identity, path and device scoping, revocation, resource limits and audit events. Apps must run inside an actual sandbox before this UI can be represented as an enforcement surface.

## Recovery and atomic updates

Restore can save and restore the normalized Mora preference object using a versioned local snapshot. It does not back up user files, packages, boot metadata or OS partitions.

The future updater should download signed metadata, verify the complete payload, stage an inactive system slot, check capacity and compatibility, run health tests, switch boot selection atomically and preserve the previous slot until first boot is accepted. Recovery must work when an update is interrupted. This flow is currently displayed as an architecture preview only.

## Compatibility boundary

Bridge reads a user-selected local file and inspects PE or ELF headers without executing it or uploading it. Detecting an x86/x64/ARM64 machine value is not evidence that the corresponding ABI or graphics stack can run.

A native compatibility environment still needs PE loading, Win32/NT services, process and memory mapping, API translation, DirectX/Vulkan/OpenGL support, audio, input, prefixes, launchers and a clear anti-cheat compatibility policy. Anti-cheat bypass is not part of this design.

## Provenance

Proof computes SHA-256 through Web Crypto when available. A digest can identify a file for comparison; it does not establish authorship, signer trust, edit history or C2PA provenance. Those require manifest parsing, signature verification, trusted certificate policy and explicit failure reporting.

## Installable web shell

The Mora shell publishes a web manifest for installation in supported browsers. Its service worker is limited to the `mora/` directory, precaches only the shell HTML, CSS, JavaScript (including `news.js` and `news-core.js`), catalogue, policy and icon files, and removes only obsolete caches with the `mora-shell-` prefix. It does not clear other applications' caches or cache cross-origin requests.

The shared palette and design constraints are defined by [Mora Design System](../MORA_DESIGN_SYSTEM.md) and [mora/theme.json](../mora/theme.json). Mora has one fixed Duck palette; it does not expose palette switching. Native toolkit adapters may map the canonical semantic tokens to their own controls, but must preserve the same brand identity, semantic roles and contrast independently.

## Responsive workspace and accessibility

Mora supports a responsive browser layout and a reduced-motion preference. Its focus and power-profile controls affect only the shell presentation. Native display migration, XR, voice, gesture input, high-contrast profiles, VRR and hardware resource scheduling require dedicated services and accessibility testing.

## Data handling

All legacy photo, budget, game, compass, device and audio content remains clearly identified as fictional demo content. New settings, news result caches and bookmarks are stored in the browser's local storage. The news provider receives user-triggered search requests; cached stories and bookmarks remain local and are not synchronized. Selected executable and provenance files are read locally by the page; the shell does not transmit them.

The local browser profile can be removed by clearing site data. The snapshot is a copy of Mora preferences only and should not be called a system restore point.

## External application integration

External projects may publish **integrations/mora/manifest.json** using **mora/app-manifest.schema.json**. The manifest describes an entry point; it does not install the app, confer trust or grant capabilities.

The legacy browser shell does not launch external processes. The native desktop uses catalogs/native-launchers.v1.json as a narrow allowlist for the four current first-party workbenches. A user click starts a fixed program and argument vector with QProcess, without a shell. Executable and working-directory paths must resolve inside the DuckOS package. No elevation, driver installation or ambient shell access is granted. The projects remain host user-space processes; this is not yet the DuckOS kernel process model.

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


## Native application coverage — first host port

The native catalog loads all 30 Mora application identities and the four current federated workbenches. Native Qt modules now provide common local functions for Files, Settings, Calculator, Clock, Notes, SHA-256 file verification, basic file metadata, rhythm profiles, task lists, journals, quick capture, knowledge cards, manual route lists, album/media labels, expense text records, game-library metadata, sharing checklists and automation-rule drafts.

The collection-style modules use a per-user app-data directory, bounded JSON lists (500 entries, 2,000 characters per entry, 1 MiB per stored collection) and atomic save. They do not secretly execute rules, send money, pair devices, locate users, launch games or access microphones.

Larger products remain separate ports: Cockos recording/audio sessions, Kavun media indexing/retouch, Po browser engine, Illidia game runtime, Unify authenticated device sync, real Gloverty automation execution, GameCharager game process orchestration, EXEdotEXE compatibility runtime, Mora AI and BAV enforcement. A catalogue entry is not evidence those services exist.
