# DAK BLACKLINE Desktop Integration v1

**Status:** integrated into the native Qt desktop proposal; branch CI and target-host validation pending.  
**Owner:** DAK.  
**Native UI:** Qt 6 Widgets / C++20 host shell.  
**Profile contract:** C11.

## Scope

BLACKLINE is integrated into the existing DAK native desktop target. It is not a screenshot-only skin and it does not replace the kernel, boot protocol, syscall ABI, compositor or driver contracts. The UI runs as a native host application and uses the existing application catalog, package-bound process launcher, native utility panels and host diagnostics.

## Ten functional desktop surfaces

1. **Command Center** — clock, active workspace, host summary and quick launch.
2. **Applications** — searchable, categorized native application catalog with explicit readiness states.
3. **Files** — safe file selection, metadata preview and the existing native file workbench.
4. **Terminal** — fixed read-only diagnostic command allowlist; no shell interpreter, arbitrary command execution, pipes or privilege escalation.
5. **System** — host OS, kernel version, architecture, logical CPU count, display and storage facts, with links to existing hardware panels.
6. **Settings** — persisted local theme, contrast, reduced-motion preference and shell scale.
7. **Store** — catalog and installed/readiness states; package installation is not simulated.
8. **Workspaces** — named local shell presets; not kernel-managed virtual desktops.
9. **Notifications** — bounded local event history stored in the user settings profile; not a system notification daemon.
10. **Control Center** — display mode, design profile and existing hardware panel links; unavailable providers are identified explicitly.

## Ten native design profiles

| Profile | Composition | Initial surface |
|---|---|---|
| mora-home | Hero dashboard and conventional dock | Command Center |
| nxe-noir | Centered, yellow-accent launcher | Applications |
| vhs-signal | Event/timeline emphasis | Notifications |
| cinematic | Large editorial canvas and dramatic panels | Command Center |
| tech-grid | Compact telemetry grid | System |
| minimal-mono | Reduced chrome and no bottom dock | Terminal |
| studio | Warm metering palette | Multimedia catalog |
| illidia-gaming | Game-focused accent palette | Games catalog |
| dev-console | Code-oriented terminal treatment | Terminal |
| control-center | Dense quick-control treatment | Control Center |

Profiles change the surface/accent palette, sidebar geometry, dock treatment/visibility, application-grid density and initial working surface. The C registry validates identifiers, descriptions, RGB values, text/accent contrast, focus contrast, minimum pointer target size, layout range and density range. Regression tests require ten unique layouts and IDs and validate all supplied definitions.

## Data and authority boundaries

- OS, kernel version, CPU architecture, logical CPU count, primary display and root-volume capacity are read from the host through Qt APIs.
- Process execution continues through the existing package-bound ApplicationLauncher, with no shell interpretation and existing path/working-directory checks.
- File metadata preview is read-only. Full file operations remain in the existing NativeApps file workbench.
- GPU/NPU, audio, gamepad and device panels are delegated to existing native hardware adapters. Unsupported sensors remain unknown; the shell does not fabricate percentages, bandwidth or temperatures.
- Workspace presets, appearance preferences and event history are local user-space settings. They do not call kernel services or mutate host power, radio, display brightness, drivers or devices.
- The Continuum state store is recorded as an available host-side object, not as a kernel-attested desktop provider. No new claim is made about a DAK compositor session.
- The application store does not install or update packages until a trusted package service and signing/policy checks are connected.

## Build and verification

From the repository root:

    cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/desktop --parallel
    QT_QPA_PLATFORM=offscreen ctest --test-dir build/desktop --output-on-failure
    QT_QPA_PLATFORM=offscreen build/desktop/duckos-desktop --validate-catalog --root "$PWD"

The C profile regression test is built with the native desktop target and links the C math library where required. The repository CI workflow builds and tests the Qt target on Linux and Windows when a pull request changes desktop-native/.

A successful host build or offscreen smoke test does not demonstrate a booted DAK kernel desktop, kernel compositor, native DAK device drivers or a production package/update service. Those remain separate acceptance gates.
