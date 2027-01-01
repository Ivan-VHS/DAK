# Potreby — first-class Duck application contract

## Product status

Potreby is a native, standalone fighting game in Duck's **Games** application category. It is not a menu mock-up, launcher placeholder, media player or system service. It owns its fighter roster, arenas, combat resolver, game state, profile, match history and future game-specific assets.

The currently recoverable runnable implementation is **0.2.0-recovered**, derived from the complete historical C++20/X11 source snapshot. The latest documented gameplay design is 0.5.0-alpha, but its complete source tree was not present in the available project material. Do not merge feature claims into the runtime until their source and tests are restored.

## First-class app behavior

1. Mora discovers Potreby through `federation/mora-workbenches.v1.json` and its native launcher manifest.
2. The app is displayed as `Potreby` in `Games` and can be launched only by an explicit user action.
3. The executable and working directory must resolve inside the installed application package.
4. Launch uses the native desktop process API (`QProcess`) with fixed manifest arguments. No shell, elevation, driver installation or implicit auto-start is permitted.
5. The app window owns its game loop and closes independently. A game crash must not terminate Mora or the desktop shell.
6. Profile and match data are scoped to the current user. They are never written into the kernel image, shared system directories or another user's home.
7. Music and effects, when restored, remain Potreby-owned user-space content. They are not added to Duck's global system audio pack.

## Runtime package contract

| Item | Linux/X11 recovered build |
|---|---|
| Application ID | `potreby` |
| Display name | `Potreby` |
| Mora category | `Games` |
| Executable | `projects/potreby/release/bin/potreby` |
| Working directory | `projects/potreby` |
| Build system | CMake 3.20+ |
| Language | C++20 |
| Display/input host backend | X11 |
| User data | `$XDG_DATA_HOME/potreby` or `$HOME/.local/share/potreby` |
| Privilege | unprivileged user process |
| Network | not required by this baseline |

`ApplicationCatalog` resolves the executable against the package root. A missing executable keeps the app visible but non-launchable with state `needs-build`. Once a package-contained executable exists and its working directory is valid, the same entry becomes `ready`.

Only the Unix/Linux launcher is declared by the recovered build. Windows and macOS entries remain absent until native backends, CI builds and runtime tests exist.

## Build and verification

From the Potreby project directory:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The build writes the launchable executable to `release/bin/potreby`. Mora's catalog test must accept both honest lifecycle states:

- `needs-build` while the binary is absent;
- `ready` when the binary exists at the manifest path and remains package-contained.

The recovered game has its own deterministic `--self-test`. The host build gate additionally runs the CLI help/version tests. GUI window creation can be smoke-tested under Xvfb; a real player acceptance pass still requires an actual display and input device.

## Game behavior preserved

The recovered build keeps the fighting-game loop and identity: the 16-fighter roster, nine arenas, the arcade/story and local-versus paths, training, fighter gallery, tactical input planning, deterministic per-cell combat resolution and the existing procedural presentation. The 0.2.0 resolver remains authoritative for this baseline.

Do not silently retrofit the generic DAK fixed-step world loop into the combat resolver. The documented 0.5 cell cadence is a game rule of the current prototype, not a claim of frame-accurate 60/120 Hz rollback simulation.

## Save migration

On first launch, Potreby checks its new profile path. If no new profile exists, it copies a known legacy `ponble/profile.dat` from the user's previous data locations. It does not overwrite existing Potreby data, delete the legacy file or perform migration from the launcher manifest.

## Relationship to Duck kernel and host desktop

Potreby is currently a normal native **user-space desktop application** running under the available host display environment. Duck's native Mora desktop owns app discovery, package boundary and launch intent. The DAK kernel is an experimental OS foundation and does not yet provide a complete production user process, graphics compositor, GPU, input, audio or game-session stack.

Accordingly, this integration does not claim direct kernel rendering, kernel audio, native GPU submission, gamepad service routing, a privileged game session or a bootable game shell. Those capabilities must arrive through separately tested Duck services and capability-gated interfaces.

## Upgrade path to the full Potreby design

- Restore the complete 0.5.0-alpha source, generated fighter/arena data and exact replay/test schemas.
- Reintegrate Stamina, Momentum, Overdrive, Dodge, Parry, Perfect Guard, Clash, arena hazards and replay v2 under regression tests.
- Restore and hash-verify the Inkbound sprites, arena assets, original MP3 and PCM16 WAV packs; keep assets in the game package.
- Add native audio and controller adapters with safe fallback when a host provider is unavailable.
- Add Combat Lab: frame/action data only where the engine exposes real values, hitbox inspection, input history, replay seek/takeover and deterministic training fixtures.
- Add online play and rollback only after deterministic simulation, transport security, replay compatibility and end-to-end network tests exist.
- Add Windows/macOS only after real builds and platform smoke tests.
- Promote kernel-backed integration only after Duck's process isolation, compositor, input, audio and capability services are implemented and validated independently.

## Non-claims

This recovered increment is not the full 0.5.0-alpha feature set, not online/rollback-ready, not a Windows/macOS release, not a kernel-mode game and not a production-certified competitive build.
