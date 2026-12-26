# Mora Signal Modern — native visual system

The native Qt 6 Widgets target `dak_mora_native` now uses one unified visual identity: **Signal Modern**. The six exploration directions have been distilled into one coherent system rather than exposed as separate themes.

## Design synthesis

- **Noir foundation:** deep graphite surfaces, layered elevation and bright readable text.
- **Studio depth:** restrained radial lighting and a low-contrast waveform detail.
- **Dev precision:** a fine alignment grid, clear borders and disciplined spacing.
- **Gaming ergonomics:** larger hit targets, comfortable control radii and strong focus states.
- **Retro restraint:** a subtle signal-line motif remains; scanlines and terminal styling are removed.
- **Light-mode clarity:** warm-neutral text hierarchy and clear surface separation are retained without a second theme.

The result is a dark-first desktop with a warm signal-yellow accent, not a collage of six competing visual languages.

## Token system

The canonical palette, shape, typography and interaction values live in `mora/theme.json`:

| Token | Value | Purpose |
|---|---|---|
| Page | `#080A0C` | Deep graphite canvas |
| Surface | `#11161A` | Main panels and controls |
| Elevated | `#1B2226` | Cards, hover and raised surfaces |
| Text | `#F4F6F3` | Primary copy |
| Muted | `#A2ABA4` | Secondary metadata |
| Signal | `#FFD84D` | Actions, focus and key status |
| Border | `#414B4D` | Panel and control definition |

Window geometry uses 20 px shell radii, 17 px card radii and 12 px controls. Interactive controls have a 44 px minimum target.

## Runtime behavior

- The desktop and its individual Mora application windows share one Qt stylesheet.
- The custom backdrop combines a low-contrast alignment grid, studio-style depth, a restrained waveform and one diagonal signal accent.
- The old six-way theme selector and per-profile persistence have been removed. Existing stale `shell/visual-profile` settings are cleared on startup.
- `shell/appearance` is recorded as `signal-modern`.
- The `--self-test` path validates that the shared `signal-modern` theme loaded and that the old multi-profile selector is absent.

## Build and verification

The existing native Qt workflow `.github/workflows/native-mora-qt.yml` builds and tests the app on Linux and Windows:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON -DBUILD_TESTING=ON
cmake --build build --target dak_mora_native --parallel
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

## Architecture boundary

This is one native Qt desktop appearance running in the host OS. Window decorations, focus, stacking, display scaling and window lifetime remain managed by Windows or Linux. It does not claim to implement the DAK kernel compositor, native display/session manager, device drivers, or a verified boot-to-desktop path. The C11 desktop core in `native/desktop` remains a separate component with its own contracts and tests.
