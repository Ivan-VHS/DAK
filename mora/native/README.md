# Mora — native Qt host

Mora is Duck's native user-session desktop companion. The host is C++17/Qt 6 Widgets; Reaper owns the policy decisions for navigation, application panels, local host actions, and explicitly confirmed workbench launches.

## What is native

- The primary desktop is a Qt `QMainWindow`.
- App panels are separate top-level Qt windows, managed by the Windows or Linux window manager.
- Native decorations, resizing, focus, stacking, screen work area, and taskbar/dock presence are provided by the host OS.
- A `QSystemTrayIcon` is enabled when the current desktop environment exposes a system tray.
- Folder selection uses `QFileDialog`; child processes use `QProcess` with a fixed, verified executable path and argument list. No shell command string is evaluated.

This is not a compositor, display manager, replacement for Explorer/GNOME/KDE, or a Duck kernel session.

## Visual profiles

The native top bar exposes six data-driven visual profiles from `mora/theme.json`:

- **Noir** — default graphite, white and signal-yellow workspace.
- **Light** — warm light surfaces with dark, high-contrast labels.
- **Studio** — creative workspace treatment with a low-contrast waveform backdrop.
- **Dev** — compact monospaced controls and an alignment grid.
- **Gaming** — larger controls and diagonal signal-yellow accents.
- **Retro** — terminal typography and subtle scanlines.

Changing a profile updates the native shell, backdrop and open Mora app windows. The choice is persisted under `shell/visual-profile` in QSettings. The `--self-test` path validates that all six profiles load from the shared theme registry and can be selected. Full profile details are in [Mora native visual profiles](../../docs/MORA_NATIVE_VISUAL_PROFILES.md).

These are six presentation profiles on the shared shell—not six separate application layouts. The Qt host remains distinct from the C11 desktop core and does not itself implement the DAK kernel compositor or boot/session manager.

## Reaper policy boundary

`mora_host_policy.rpr` imports the canonical `shell_contract.rpr` and `experience_shell.rpr` policies. The C++ bridge invokes only this fixed entry module using a bounded `program_args()` array. It validates the JSON report shape and fails closed for process launches and policy-controlled host operations when Reaper is missing, times out, or returns malformed output.

Current Reaper-owned decisions:

- Page route validity: `desktop`, `applications`, `workspaces`.
- Built-in app panel allowlist.
- Read-only workbench panel access.
- Explicitly confirmed workbench launch requests.
- The selected-folder browsing action and destructive-action confirmation policy.

The Qt host still owns rendering and the OS adapter. The workbench launcher independently verifies that the executable resolves under a trusted DAK checkout and starts it with `QProcess`; Reaper approval does not bypass that path check.

Presentation-only navigation and local panels remain available when the policy runtime is unavailable. External process launch and policy-gated filesystem actions remain disabled. This is a transitional bridge to a future native Reaper runtime/ABI, not a claim that Reaper currently emits the Qt binary.

## Build

Requirements:

- CMake 3.16+
- C++17 compiler
- Qt 6.4+ Widgets
- Python 3.10+ at runtime for the current Reaper reference policy runtime
- The `projects/reaper` source package (submodule/check-out)

From the DAK repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON -DBUILD_TESTING=ON
cmake --build build --target dak_mora_native --parallel
ctest --test-dir build --output-on-failure
cmake --install build --prefix staging
```

The install tree contains the Qt executable, Mora theme/catalogue, Reaper policy modules, and the Reaper package when its source directory is present.

Before running the installer, stage the Qt runtime alongside the CMake install tree. The GitHub Actions workflow performs these steps automatically.

Windows PowerShell:

```powershell
& "$env:QT_ROOT_DIR\bin\windeployqt.exe" --release --compiler-runtime ".\staging\bin\dak_mora_native.exe"
```

Linux (Qt 6 xcb/XWayland runtime bundle):

```bash
mkdir -p staging/lib staging/plugins/platforms
cp -a "$QT_ROOT_DIR"/lib/libQt6*.so* staging/lib/
cp -a "$QT_ROOT_DIR"/plugins/platforms/libqxcb.so staging/plugins/platforms/
# Optional for headless smoke tests:
cp -a "$QT_ROOT_DIR"/plugins/platforms/libqoffscreen.so staging/plugins/platforms/ 2>/dev/null || true
```

The Linux bundle still depends on the host's XCB/XWayland system libraries. For local builds, verify these runtime dependencies on the target distribution before shipping.

## Install on the current user

Extract the installed bundle, then run:

Windows PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\install_windows.ps1
```

Optional sign-in startup:

```powershell
powershell -ExecutionPolicy Bypass -File .\install_windows.ps1 -AutoStart
```

Linux:

```bash
bash ./install_linux.sh
```

Optional sign-in startup:

```bash
bash ./install_linux.sh --autostart
```

Both installers are user-scoped and do not require administrator/root privileges. Uninstall using `uninstall_windows.ps1` or `uninstall_linux.sh`. Application settings are preserved.

## Maturity boundary

The Qt host uses native OS-managed windows on Windows and Linux. Some app panels are still catalogue or read-only surfaces; device control, privileged power operations, a system compositor, global taskbar ownership, and kernel integration are not implemented by this host. The DAK capability broker remains a separate future enforcement layer; the present Reaper policy bridge is an application-level authorization boundary, not a kernel capability grant.
