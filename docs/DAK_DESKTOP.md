# DAK Desktop — native host shell and browser demonstration

**Project:** Ivan-VHS/DAK  
**Architecture and engineering direction:** Ivan-VHS  
**DAK policy language:** Reaper  
**Native host UI adapter:** Qt 6 Widgets / C++17  
**Browser demo:** `desktop/demo/index.html`

## Architecture boundaries

DAK Desktop contains three separately verified layers:

1. **Native host desktop.** The Qt 6 application creates separate top-level windows, uses the host OS window manager for focus and input routing, and persists local shell preferences. It is a native application on the host OS, not a kernel-launched DAK session.
2. **Reaper policy layer.** `dakos/ui/shell_policy.rpr` validates workspace IDs, density profiles, window modes/actions, user-session scope, geometry, window counts, focus targets and versioned session snapshots. It does not allocate kernel surfaces, route hardware input or enforce process isolation.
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

## Run the HTML demo

Open `desktop/demo/index.html` directly in a modern browser. It has no external dependencies and works offline. Sample device/resource values are illustrative. The local note editor writes only to browser storage.

Keyboard: `Ctrl+K` opens a Reaper panel, `Ctrl+1/2/3` select Home/Apps/Workspaces, and `Escape` closes the top demo window.

## Native shell backend

The Qt shell panels are backed by the reusable C++17 `dak_shell_backend` module. It is compiled and tested independently of Qt, so local file/process/snapshot/PE/clipboard/notification/profile services remain testable on build agents without a GUI toolkit.

The native panels now cover bounded file search, host diagnostics and process inventory, user-confirmed snapshots and rollback, PE/DLL inspection, explicit EXE launch, local privacy settings, manual clipboard vault, local notification centre, deterministic allowlisted terminal/assistant commands, telemetry CSV import, window tiling, and persisted audio/gamepad/workspace preferences. Each panel is a Qt host application surface; it does not grant kernel or driver privileges.

See [DAK Native Shell Backend v1](DAK_SHELL_BACKEND.md) for the API map, limits, build gates and non-claims.

## Reaper contracts

The Reaper policy is imported by `contract_tests.rpr` and exercised by tree-walk and VM CI jobs. It rejects unknown workspaces/profiles/actions, privileged machine scope, invalid window geometry, excess windows and invalid session snapshots.

## Authoring and design standard

This work applies the Ivan-VHS engineering style: explicit contracts, bounded inputs, deterministic policy functions, readable `craft` names, narrow responsibilities and evidence-based maturity claims. The interface uses Imperial Noir & Glass: near-black surfaces, restrained warm gold, monochrome typography, thin borders and reduced-motion support.

**Architecture and engineering credit: Ivan-VHS.** Toolkit and peer-project licenses remain separate and must be respected.


## Native host hardware services

The separate `desktop-native/` target owns Windows host adapters for per-adapter DXGI process-memory budgets, PDH GPU/NPU engine counters, SetupAPI safe-class device state changes, XInput/DirectInput controller polling, MMDevice/WASAPI PCM routing, and local ONNX Runtime inference. The optional Windows build enables DirectML; ONNX Runtime 1.24+ plugin libraries can be user-selected for compatible GPU/NPU execution providers.

These remain host OS services. The Reaper System Runtime and DABI64 codec now define distinct operations and capabilities for these features, and the in-memory queue has host tests, but DAK does not yet create a ring-3 desktop process or expose a kernel-attested desktop IPC endpoint. See [DAK Host Hardware Services v1](DAK_HOST_HARDWARE_V1.md) and [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md).

## Federated specialist workbenches

The native catalogue now exposes the specialist repositories through their real execution boundaries:

- **Reaper Studio** starts the repository's `reaper_desktop.py` GUI entrypoint as a separate user-session window; the C17 CLI remains a toolchain component rather than a substitute for the IDE.
- **Pytyliki** launches its Win32 Processor Workstation when that target is built. On platforms without that GUI target, the catalog keeps the bounded CLI/profile route explicit instead of claiming a native window exists.
- **OPlague** launches the existing full read-only `oplague_app.py` workbench as a separate local GUI process. Its device and package inspection remains read-only; no driver install, package extraction, or native DLL loading is delegated to the desktop.
- **VentuSample** launches its existing Qt audio workstation and retains offline rendering and its native DSP ownership.
- **Kaskad Research** opens the pinned local `site/index.html` from the bundled Kaskad source tree in the system browser. It is a static, read-only mathematical research portal—not a second programming runtime, proof checker, or general-purpose shell.

The Kaskad source is pinned as a submodule. The document launcher accepts only the package-contained manifest path and revalidates the canonical path before opening it; arbitrary user-selected paths are not passed to the document handler. The launcher registry remains no-shell, fixed-argument, user-initiated, and non-elevated.

The OPlague Rust/Slint surface remains a separate native implementation track until its page actions are connected to the full inspection services and pass feature-parity tests; DAK does not advertise that smaller prototype as the complete workbench. The Kaskad portal is checked as a bundled static document. Native DAK remains a host application; these integrations do not claim that the Stage 1 kernel starts the applications.
