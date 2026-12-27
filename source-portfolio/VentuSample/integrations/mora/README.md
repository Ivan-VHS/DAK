# VentuSample — DAK Desktop registration

**Status:** specified, not activated.  
**Purpose:** optional registration of the VentuSample host-native desktop application.

## Manifest contract

`manifest.json` follows the versioned DAK host-desktop application manifest and records platform-specific Qt desktop entry points:

- Windows: `build/Release/VentuSample.exe`
- Linux: `build/VentuSample`

Both targets require the desktop build to have completed with Qt 6 Widgets available. The portable core build does not produce a desktop application.

The manifest is not an active launcher. The DAK browser reference preview cannot start native programs; the Qt 6 host-native shell does not execute manifest command strings. No process broker, packaging hook or device/audio permission is introduced here.

## Build

Use the project's CMake workflow. On Windows, configure with MSVC and Qt 6 Widgets; on Linux, use the documented CMake/Ninja/Qt 6 desktop build. Run CTest before using the generated executable.

## Security and audio boundary

A future native launcher must validate the manifest and executable path beneath a trusted installation root, choose only the entry point for the current platform, pass arguments without shell interpolation and request explicit operator approval.

Project: [Ivan-VHS/VentuSample](https://github.com/Ivan-VHS/VentuSample). Project author/developer: Ivan-VHS.

## Mora window profile

See [window-profile.v1.json](window-profile.v1.json). The VentuSample workspace uses the primary surface for cohesive packs and waveform/sample preview, with generation settings and source lineage in the context panel and offline render/export actions in the action row. A floating preview may be used only as a non-blocking, explicitly controlled audition surface. Mora supplies global task switching; VentuSample remains an offline sample-generation tool, not a real-time DAW or audio-device service. The profile remains **specified, not activated**.
