# Mora — native Qt host

Mora is DAK's native user-session desktop companion. The host is C++17/Qt 6 Widgets; Reaper owns the policy decisions for navigation, application panels, local host actions, and explicitly confirmed workbench launches.

## What is native

- The primary desktop is a Qt `QMainWindow`.
- App panels are separate top-level Qt windows, managed by the Windows or Linux window manager.
- Native decorations, resizing, focus, stacking, screen work area, and taskbar/dock presence are provided by the host OS.
- A `QSystemTrayIcon` is enabled when the current desktop environment exposes a system tray.
- Folder selection uses `QFileDialog`; child processes use `QProcess` with a fixed, verified executable path and argument list. No shell command string is evaluated.

This is not a compositor, display manager, replacement for Explorer/GNOME/KDE, or a DAK kernel session.

## Unified visual system

The native top bar and every app window share one appearance: **Signal Modern**. It combines the graphite depth of Noir, studio-style ambience, Dev's restrained alignment grid and Gaming's comfortable control sizing. The Retro scanlines and separate Light/Studio/Dev/Gaming themes are no longer runtime modes.

The palette, typography, shapes and minimum target sizes are defined in `mora/theme.json`. The native Qt shell paints a quiet grid, subtle waveform and a single diagonal signal accent; it keeps the surface calm instead of layering multiple decorative effects. The former six-way selector has been removed. Startup clears the obsolete `shell/visual-profile` preference and records `shell/appearance=signal-modern`.

See [Mora Signal Modern visual system](../../docs/MORA_NATIVE_VISUAL_PROFILES.md) for the design tokens and build contract.

This is one host-native Qt appearance. It remains distinct from the C11 desktop core and does not itself implement the DAK kernel compositor or boot/session manager.

## DAK Signal Cursor Pack

The native shell includes a 16-state cursor family rendered from vector primitives by the Qt host. Open the gear button to access the cursor panel in workspace settings. The panel stores enablement, scale (24/32/40/48 px) and Busy/Progress animation preferences in the local DAK Desktop settings profile.

The pack is applied only to Mora Qt widgets. Native window-frame resizing, host-owned system dialogs and the system cursor outside Mora remain under Windows/Linux control. See the versioned [cursor pack manifest](../cursors/cursor-pack.v1.json).

## Reaper policy boundary

`mora_host_policy.rpr` imports the canonical `shell_contract.rpr` and `experience_shell.rpr` policies. The C++ bridge invokes only this fixed entry module using a bounded `program_args()` array. It validates the JSON report shape and fails closed for process launches and policy-controlled host operations when Reaper is missing, times out, or returns malformed output.

Current Reaper-owned decisions:

- Page route validity: `desktop`, `applications`, `workspaces`.
- Built-in app panel allowlist.
- Read-only workbench panel access.
- Explicitly confirmed workbench launch requests.
- The selected-folder browsing action and destructive-action confirmation policy.

The Qt host still owns rendering and the OS adapter. The workbench launcher independently verifies that the executable resolves under a trusted DAK checkout and starts it with `QProcess`; Reaper approval does not bypass that path check. The root marker is the pair `federation/repositories.v4.json` and `mora/system-modules.v1.json`. The currently allowlisted native launchers are Reaper, Pytyliki, OPlague, VentuSample, Noi and Builder-UPT; other project panels remain read-only until their own reviewed adapters exist.

Presentation-only navigation and local panels remain available when the policy runtime is unavailable. External process launch and policy-gated filesystem actions remain disabled. This is a transitional bridge to a future native Reaper runtime/ABI, not a claim that Reaper currently emits the Qt binary.

## Build

Requirements:

- CMake 3.16+
- C++17 compiler
- Qt 6.4+ Widgets
- Python 3.10+ at runtime for the current Reaper reference policy runtime; Builder-UPT's launcher requires Python 3.11+ and Tk, while Noi requires an installed `noi` entry point plus FFplay/FFmpeg
- The `source-portfolio/Reaper` source package (materialized source snapshot)
- The pinned peer source portfolio under `source-portfolio/` when the materialization workflow has completed

From the DAK repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON -DBUILD_TESTING=ON
cmake --build build --target dak_mora_native --parallel
ctest --test-dir build --output-on-failure
cmake --install build --prefix staging
```

The install tree contains the Qt executable, Mora theme/catalogue, Reaper policy modules, the pinned federation registry, and all 11 peer source snapshots under `share/duck/source-portfolio/`. The complete source archive is installed for browse/build workbench access; third-party runtime dependencies are not silently installed.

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


## DAK Signal — default system cursor integration

Mora packages DAK Signal from `mora/cursors`: 16 semantic roles, multi-size Windows `.cur` assets, animated Working/Busy `.ani` states, Linux Xcursor files, vector masters, web cursor styles and a versioned integration contract.

Build and validate the generated platform assets:

```sh
python -m pip install -r mora/cursors/requirements-build.txt
python mora/cursors/tools/build_theme.py --preview
python mora/cursors/tools/test_theme.py
```

The Mora installers activate DAK Signal for the current user by default:

Windows PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\\install_windows.ps1
```

Linux:

```bash
bash ./install_linux.sh
```

Use `-NoCursorApply` on Windows or `--no-cursor-apply` on Linux to opt out. Uninstall restores the previous user cursor scheme from the saved snapshot.

**Application coverage:** all built-in Mora panels share `mora/cursors/web/cursors.css` through the desktop's global stylesheet. It maps links, buttons, text inputs, disabled controls, dragging, resize edges, precision selection and busy states to the 16-role family. Native Qt applications and other desktop applications inherit the current user's OS cursor scheme, including standard Qt cursor shapes; DAK does not install a permanent global Qt override that would erase semantic pointer roles.

Linux activation is automatic on supported GNOME, XFCE and KDE sessions. Other environments receive the installed Xcursor theme and may require selecting **DAK-Signal** in their pointer settings. This is a user-session host integration, not a claim that the current Qt Mora companion is a DAK kernel compositor or that it controls every Wayland surface.
