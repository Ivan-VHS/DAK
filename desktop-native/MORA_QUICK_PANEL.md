# Mora Quick Panel

**Surface:** Mora Native Desktop / Blackline shell  
**Implementation:** Qt 6 Widgets, C++20  
**Scope:** host-side desktop adapter; not a kernel-launched DAK session

## Purpose

The Quick Panel is the compact, everyday system surface for Mora. It reduces navigation friction by placing session selection, a truthful local status snapshot and shortcuts to existing system pages behind one top-bar control.

Open it with **QUICK PANEL** in the top bar or **Ctrl+Shift+Space**.

## Included

- **Workspace selector:** DAK, DEV, AUDIO and GAMES. Selection reuses the existing workspace-to-profile mapping and persists the workspace/active key through QSettings.
- **Visual profile selector:** mirrors the existing profile catalogue and applies the same native shell profile as the top-bar selector.
- **Host platform:** operating-system name and host architecture reported by Qt.
- **Root storage:** real capacity and free-space data from QStorageInfo.
- **Application routes:** count of catalogue entries with either a registered native action or a launchable process.
- **Local session:** reports whether the host-side Continuum store is attached and counts entries in the local notification journal.
- **Navigation:** direct routes to System, Settings, Workspaces, Events and Control Center.

## Trust and capability boundaries

This is an observational host-side panel. It does not claim to expose kernel telemetry, and it does not change radio state, brightness, power plans, drivers, CPU scheduling or network routes. Missing providers remain explicitly unavailable elsewhere in the shell. A catalogue entry is counted as having a native launch route only when its native action or process-launch contract is present; this does not certify that the target application has been independently runtime-tested.

Workspace and visual-profile choices use the existing local settings store. No network sync, background collection or remote telemetry is added.

## Verification

The panel is part of the dak-desktop Qt target. The existing native-desktop-smoke CTest invokes the shell contract, which now requires the Quick Panel control to be constructed. Run the standard desktop-native CMake build and the native-desktop-smoke test. The GitHub pull-request workflow remains the authoritative build result for this branch.
