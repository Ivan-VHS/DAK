# DAK Shell — desktop companions and Android launcher

DAK Shell extends the DAK visual language onto other operating systems without pretending to replace their kernels, system services or protected desktop components.

## Platform contract

| Platform | Delivery surface | Installation model | Boundary |
|---|---|---|---|
| Windows 10/11 | Native Qt Mora desktop companion | Portable ZIP; run `dak-desktop.exe` | Does not replace Explorer or patch the shell registry |
| Linux (Ubuntu/Fedora/Arch) | Native Qt Mora desktop companion | TAR.GZ; install Qt 6 runtime dependencies and run launcher | Does not replace GNOME/KDE/Sway or become a privileged compositor |
| macOS 12+ | Native Qt Mora desktop companion | ZIP containing app bundle | Does not replace Finder, Dock or WindowServer |
| Android 12–14 | Independent DAK Shell HOME launcher | Debug-signed preview APK; select it as the Home app | Not a ROM, firmware, Accessibility service or DAK Anthem image |

The desktop target reuses the existing Qt 6 host in `src/desktop-native/`. The Android target lives separately in `src/desktop-native/android-launcher/`; it is not merged with the DAK Anthem mobile operating-system track at `src/mobile-dak/`.

## Theme source of truth

`design-system/dak-shell.tokens.v1.json` contains semantic colors, typography, spacing, radii, elevation, icon and motion tokens. Generate resources with:

```sh
node tools/dak-shell/build-theme-tokens.mjs
node tools/dak-shell/test-theme-tokens.mjs
```

The compiler emits CSS variables, XAML resource dictionaries, SwiftUI Color extensions and Android XML color resources for Sovereign Dark, Plasma Night and Crimson Alert. Font family names are fallback declarations, not bundled font files; include third-party fonts only with redistribution rights. Platform hosts must retain native keyboard, focus, accessibility and windowing conventions.

Crimson Alert increases UI scale and removes non-essential animation. It is a high-contrast design intent, not an accessibility certification; rendered contrast still needs per-component and per-platform measurement.

## Installation

### Windows 10/11

Download and extract `dak-shell-windows-x64.zip`. For a user-local install, run `powershell -ExecutionPolicy Bypass -File .\\install-windows.ps1`; it places DAK Shell under `%LOCALAPPDATA%\\Programs\\DAK Shell` and adds a Start Menu shortcut without administrator rights. Remove it with `uninstall-windows.ps1`. You may also launch `dak-desktop.exe` directly. The companion does not write shell registry settings or replace Explorer.

### Linux

Download `dak-shell-linux-x64.tar.gz`, extract it and install the Qt 6 runtime libraries required by the build on Ubuntu/Fedora/Arch. Run `./install-linux.sh` for a user-local installation (no sudo); remove it later with `./uninstall-linux.sh`. You can also launch it directly with `./launch-dak-shell.sh`. The archive is a portable Qt app bundle, not a distro-specific .deb/.rpm package.

### macOS 12+

Download `dak-shell-macos.zip`, extract the complete `dak-shell-macos` folder and move that folder to Applications. Open `dak-desktop.app` inside it; keep the sibling `mora/`, `catalogs/`, `federation/` and `design-system/` runtime folders together with the app bundle. Unsigned preview builds may trigger Gatekeeper. A signed and notarized package will be offered only after Apple Developer signing credentials and notarization are configured.

### Android 12–14

Download `dak-shell-android-universal-debug.apk`, open it and approve installation for the browser/file manager that downloaded it. Start DAK Shell and choose it as the default Home app when Android presents the Home-app chooser. The launcher uses public PackageManager APIs and does not request Accessibility, Device Admin, overlay, location or network privileges.

The Android preview is debug-signed. It is not a Play Store/F-Droid production release and is not a phone firmware image.

## Select a desktop theme

For a local source checkout, run `node tools/dak-shell/prepare-local-themes.mjs` once to generate and copy the Qt runtime themes. Set `DAK_SHELL_THEME` to `sovereign-dark`, `plasma-night` or `crimson-alert` before launching Mora. On Linux: `DAK_SHELL_THEME=plasma-night ./launch-dak-shell.sh`. On Windows PowerShell: `$env:DAK_SHELL_THEME='crimson-alert'; & "$env:LOCALAPPDATA\\Programs\\DAK Shell\\dak-desktop.exe"`. macOS can launch the packaged executable from Terminal with the same environment variable. Unknown values safely fall back to the existing Mora theme. On Android, tap the theme label in the launcher header to cycle between presets.

## Downloads and releases

- [DAK Shell release list](https://github.com/Ivan-VHS/DAK/releases?q=dak-shell)
- [Windows ZIP](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-windows-x64.zip)
- [Linux TAR.GZ](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-linux-x64.tar.gz)
- [macOS ZIP](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-macos.zip)
- [Android debug APK](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/dak-shell-android-universal-debug.apk)
- [SHA256SUMS](https://github.com/Ivan-VHS/DAK/releases/download/dak-shell-v0.1.0/SHA256SUMS)

The versioned asset URLs become downloadable after the first matching tag is built and published. The workflow uses `dak-shell-vX.Y.Z`; do not treat links as live before the release exists. Existing DAK ISO releases are separate OS images, not shell installers.

## Build and verification

Desktop build: `cmake -S src/desktop-native -B build/dak-shell -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`, then `cmake --build build/dak-shell --parallel` and `ctest --test-dir build/dak-shell --output-on-failure`.

Android build: use JDK 17, Android SDK 35, NDK 27.2.12479018, CMake 3.22.1 and Gradle 8.9; run `gradle -p src/desktop-native/android-launcher :app:testDebugUnitTest` and `gradle -p src/desktop-native/android-launcher :app:assembleDebug`.

CI validates token compilation and builds desktop/mobile preview artifacts. It does not equal a 24-hour soak test, 50-person user beta, full hardware compatibility certification, Play Store/F-Droid approval or Apple notarization. Those remain release gates.

## Ecosystem integration

See [DAK Shell ecosystem integration map](ECOSYSTEM_INTEGRATION.md) for bounded contributions from all currently accessible DAK repositories. Each peer project keeps its own product identity, architecture and trust boundary.