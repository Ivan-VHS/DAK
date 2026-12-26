# Mora native visual profiles

The Qt 6 Widgets target `dak_mora_native` exposes six switchable presentation profiles from the native top bar. The profile registry is stored in `mora/theme.json` under `visualProfiles`; the C++ loader validates all palette values and geometry bounds before accepting the six-entry registry. If the registry is invalid, the shell retains a built-in fallback so the desktop remains launchable, while `--self-test` fails to make the invalid shared data visible to CI.

| Profile | Intended use | Native treatment |
|---|---|---|
| Noir | Everyday default | Matte graphite, white text, signal-yellow accent |
| Light | Reading and office work | Warm white surfaces, dark labels, accessible golden text and visible control borders |
| Studio | Media and creative work | Deep surfaces, softer geometry and waveform backdrop |
| Dev | Engineering | Monospaced typography, compact controls and alignment grid |
| Gaming | Illidia and game library | Larger control geometry and diagonal signal-yellow backdrop |
| Retro | Classic terminal workspace | Square controls, terminal typography and subtle scanlines |

## Runtime behavior

- The selector is a native `QComboBox`, not a web control.
- A profile change updates the Qt desktop stylesheet and custom backdrop painter.
- Already-open Mora application windows receive the selected stylesheet too.
- The active profile persists as `shell/visual-profile` in QSettings and is restored at startup.
- The CTest smoke path requires all six profiles to parse from the shared JSON registry and switches through all six selector entries.

## Build and verification

The native Qt build workflow is `.github/workflows/native-mora-qt.yml` and tests both Linux and Windows Qt 6 builds:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON -DBUILD_TESTING=ON
cmake --build build --target dak_mora_native --parallel
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

CMake passes absolute application-catalogue and theme paths to the native target so the installed executable loads the shared data rather than relying on its working directory.

## Architecture boundary

The Qt application is a native host-OS desktop companion. Window decorations, focus, stacking, display scaling and top-level window lifetime remain owned by Windows or Linux. The visual profiles are presentation choices on one shared shell; they do not implement six separate app layouts, the DAK kernel compositor, native display/session manager, device drivers, or a verified boot-to-desktop path. The C11 desktop core in `native/desktop` remains a separate component with its own unit tests and is not silently represented as the Qt host's compositor.
