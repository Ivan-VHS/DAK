# DAK Desktop — native host shell and browser demonstration

**Project:** Ivan-VHS/DAK  
**Architecture and engineering direction:** Ivan-VHS  
**OS owner:** DAK
**Policy language:** Reaper (language/toolchain dependency)  
**Native host UI adapter:** Qt 6 Widgets / C++17  
**Browser demo:** `desktop/demo/index.html`

## Architecture boundaries

DAK owns the desktop and mobile operating-system source. Reaper is used as the policy language; it does not own the DAK desktop or the operating system. DAK Desktop currently contains three separately verified layers:

1. **Native host desktop.** The Qt 6 application creates separate top-level windows, uses the host OS window manager for focus and input routing, and persists local shell preferences. It is a native application on the host OS, not a kernel-launched DAK session.
2. **DAK policy layer written in Reaper.** DAK-owned `.rpr` modules validate workspace IDs, density profiles, window modes/actions, user-session scope, geometry, window counts, focus targets and versioned session snapshots. They do not allocate kernel surfaces, route hardware input or enforce process isolation. The new cross-platform contracts live under `policy/specs/ui/` and are tested by `policy/tests/cross_platform_shell_v1.rpr`.
3. **HTML demo.** `desktop/demo/index.html` is a dependency-free interactive visual reference. It offers navigation, app discovery, movable demo windows, local notes and workspace presets. It does not run host commands, install packages, open arbitrary filesystem paths or launch processes. Resource/device values are labelled demo data.

The x86_64 Stage 1 boot path remains unchanged. It does not launch Qt, browser content, application processes or a kernel compositor.

## Build the native host desktop

Requirements: CMake 3.21+, a C++17 compiler and Qt 6.4 Widgets.

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure -R dak-native-desktop-smoke
```

Run `build/dak-native/dak_desktop_native` (use the matching configuration output directory on Windows). The target is optional if Qt 6 Widgets is not installed; CMake reports the target as skipped rather than claiming a native build succeeded.

The native smoke test checks navigation and creation of separate top-level host windows. It does not test a DAK kernel compositor or target-OS input drivers.

### Native Mora Control Center

The Qt host desktop contains a **SYSTEM CONTROL** action. It opens a native Qt 6 Widgets catalogue window backed by `control-center/catalog.json`; local file openings are validated by the C11 repository-path policy and then constrained to the canonical repository root. A separate offscreen smoke test is available:

```sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target duckos-desktop dak-repository-path-policy-tests --parallel
ctest --test-dir build/dak-desktop-native --output-on-failure -R "native-repository-path-policy|native-desktop-control-center-smoke"
```

The browser Control Center and desktop demo remain optional visual references. The native desktop does not embed HTML, WebView or a local HTTP server.

## Run the HTML demo

Open `desktop/demo/index.html` directly in a modern browser. It has no external dependencies and works offline. Sample device/resource values are illustrative. The local note editor writes only to browser storage.

Keyboard: `Ctrl+K` opens a Reaper panel, `Ctrl+1/2/3` select Home/Apps/Workspaces, and `Escape` closes the top demo window.

## Native shell backend

The Qt shell panels are backed by the reusable C++17 `dak_shell_backend` module. It is compiled and tested independently of Qt, so local file/process/snapshot/PE/clipboard/notification/profile services remain testable on build agents without a GUI toolkit.

The native panels now cover bounded file search, host diagnostics and process inventory, user-confirmed snapshots and rollback, PE/DLL inspection, explicit EXE launch, local privacy settings, manual clipboard vault, local notification centre, deterministic allowlisted terminal/assistant commands, telemetry CSV import, window tiling, and persisted audio/gamepad/workspace preferences. Each panel is a Qt host application surface; it does not grant kernel or driver privileges.

See [DAK Native Shell Backend v1](DAK_SHELL_BACKEND.md) for the API map, limits, build gates and non-claims.

## DAK desktop and mobile policy

The shared MORA, desktop-session and mobile-app policy is documented in [DAK Cross-Platform Shell Policy v1](DAK_CROSS_PLATFORM_SHELL_POLICY_V1.md). All OS-specific source and tests stay in DAK; Reaper remains the language/toolchain implementation.

## Reaper contracts

The Reaper policy is imported by `contract_tests.rpr` and exercised by tree-walk and VM CI jobs. It rejects unknown workspaces/profiles/actions, privileged machine scope, invalid window geometry, excess windows and invalid session snapshots.

## Authoring and design standard

This work applies the Ivan-VHS engineering style: explicit contracts, bounded inputs, deterministic policy functions, readable `craft` names, narrow responsibilities and evidence-based maturity claims. The interface uses Imperial Noir & Glass: near-black surfaces, restrained warm gold, monochrome typography, thin borders and reduced-motion support.

**Architecture and engineering credit: Ivan-VHS.** Toolkit and peer-project licenses remain separate and must be respected.


## Native host hardware services

The separate `desktop-native/` target owns Windows host adapters for per-adapter DXGI process-memory budgets, PDH GPU/NPU engine counters, SetupAPI safe-class device state changes, XInput/DirectInput controller polling, MMDevice/WASAPI PCM routing, and local ONNX Runtime inference. The optional Windows build enables DirectML; ONNX Runtime 1.24+ plugin libraries can be user-selected for compatible GPU/NPU execution providers.

These remain host OS services. The Reaper System Runtime and DABI64 codec now define distinct operations and capabilities for these features, and the in-memory queue has host tests, but DAK does not yet create a ring-3 desktop process or expose a kernel-attested desktop IPC endpoint. See [DAK Host Hardware Services v1](DAK_HOST_HARDWARE_V1.md) and [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md).

## MORA Native Desktop Shell v1

The visual desktop surface, catalogue-backed Start menu, app grid, pinned and running-window dock, four DAK-owned shell workspaces, quick settings, calendar and bounded local shell notification panel are implemented in `desktop-native/src/desktop_window.cpp`. The shared C11 geometry and motion-budget contract is `foundation/desktop_scene.h` / `.c`; its regression target is `native-desktop-scene-contract`.

This is a host-native Qt shell. The taskbar and four workspaces manage DAK-owned Qt dialogs only; external application processes remain under the host OS window manager. The implementation does not claim a kernel-owned compositor or system-wide notification service. See [MORA Desktop Shell v1 implementation addendum](DAK_DESKTOP_ADDENDUM.md) and [task NEXT-10](engineering/next10/mora-native-desktop-shell-v1.md).

Qt 6.4+ Widgets build and offscreen smoke verification are required before treating the native UI as platform-verified.
