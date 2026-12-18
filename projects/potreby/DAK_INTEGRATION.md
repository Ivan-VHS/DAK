# Potreby on DAK — integration contract

## Product boundary

Potreby is an independent native fighting-game process. DAK owns discovery, trusted launch intent, package containment, user profile/session coordination and future device-service routing. Potreby retains its own roster, combat resolver, cell timing, arenas, effects, replay format and game-owned music.

The game is not a DAK system audio bundle. MP3/WAV assets are not installed into the kernel, system image or global audio-player catalogue.

## Current DAK host integration

The DAK native desktop loads the Mora workbench registry and native launcher manifest. Potreby is registered in both:

- `federation/mora-workbenches.v1.json`: app ID, display name, Games category and project path;
- `catalogs/native-launchers.v1.json`: package-relative executable targets for Unix, Windows and a reserved macOS slot;
- `desktop-native/src/application_catalog.cpp`: optional workbench category is now honoured, defaulting to Developer Tools for existing entries;
- `desktop-native/tests/test_application_catalog.cpp`: verifies Potreby is Games and remains `needs-build` until its binary exists.

Launcher rules remain QProcess, fixed manifest arguments, explicit user launch, package-contained executable and working directory, no shell, no elevation and no driver installation.

| Host | Registered executable |
|---|---|
| Linux/Unix | `projects/potreby/release/bin/potreby` |
| Windows | `projects/potreby/release/bin/potreby.exe` |
| macOS | Reserved path only; backend is not verified or supported by this increment |

No executable is committed by this integration slice. The full available C++ source is 0.2.0 while the latest playable-alpha description is 0.5.0; its complete source tree is missing. The app catalog must show `needs-build`, not a fake successful launch.

## Game-engine and device-service seam

DAK contains a bounded C17 game-engine substrate with fixed-step world advancement, input/event queues, render snapshots and an audio-cue event API. DAK's game-runtime architecture still marks graphics runtime, presentation/compositor, audio runtime and input routing as planned; the kernel does not provide a complete user-mode graphics/audio/input stack.

- Keep the Potreby C++20 resolver authoritative for damage, priority, stamina, Momentum, cell packing and replay outcomes.
- Do not turn the 0.78-second tactical cell resolver into a 60/120 Hz combat loop merely to fit the generic DAK engine.
- Adapt keyboard/controller events to DAK input records only after the provider and lifecycle contract are implemented.
- Translate game audio cues to bounded DAK audio events when the provider exists. An audio-cue event is not an MP3 decoder or completed playback backend.
- Keep audio in the game process during migration. Historical `ffplay` remains optional and must not block combat/rendering.
- Render integration initially uses the host desktop/window path. Kernel-owned display surfaces and GPU submission require separate DAK delivery gates and hardware evidence.

DAK Native Desktop documents host-side XInput/DirectInput inventory and WASAPI output for DAK-owned streams. Those are host-OS adapters, not kernel-owned DAK drivers. Potreby gamepad support remains future work; keyboard controls are the documented baseline.

## User data and session handling

Legacy save roots:
- `$XDG_DATA_HOME/ponble`
- `$HOME/.local/share/ponble`
- `$HOME/.ponble`
- `%APPDATA%/Ponble`

Target roots:
- `$XDG_DATA_HOME/potreby` or `$HOME/.local/share/potreby`
- `%APPDATA%/Potreby`

Migration must be idempotent, preserve replay/profile files and hashes, avoid overwriting conflicts and retain a recoverable source copy until verification passes. Do not run migration from the launcher manifest.

Potreby can publish a versioned game profile describing executable identity, architecture, renderer/audio/input requirements, content root, user-data root and compatibility state. A profile is metadata and grants no process, GPU, audio, DMA or scheduler authority by itself.

## Required next gates

1. Import the complete 0.5.0-alpha source and referenced data/audio/sprite/test assets.
2. Reconcile every historical file, then rename namespaces, executable names, replay schemas, save paths, packaging labels and CI metadata to Potreby.
3. Rebuild on Linux and Windows; run GCC/Clang, CTest, self-test, sanitizers, asset hash checks and GUI/audio smoke.
4. Add bounded input/audio/render adapters; keep device access behind DAK providers and capability checks.
5. Add game-profile registration and Illidia library metadata once the native game-library service is wired into Mora.
6. Validate session lifecycle and restore behavior; measure frametime, input-to-present and audio underruns on hardware.
7. Promote kernel-level support only after DAK's process loader, address spaces, display/input/audio drivers and authenticated service boundary pass their own gates.

## Non-claims

This increment does not claim a bootable kernel game session, kernel compositor, native GPU driver, kernel audio device path, native gamepad route, online matchmaking, rollback netcode, anti-cheat certification, Windows build success or a production-ready release.
