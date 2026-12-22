# Potreby — first-class DAK application contract

## Product status

Potreby is a native standalone fighting game in DAK's **Games** category. It owns its roster, arenas, combat resolver, game state, profile, match history and game-specific assets. It is not a menu mock-up, launcher-only record or system audio player.

The recovered runnable implementation is **0.2.0-recovered**, derived from the complete historical C++20/X11 source snapshot and packaged in a hash-pinned source archive. The latest documented gameplay design is 0.5.0-alpha, but its complete source tree was not present in the available materials. Features from that newer specification must not be represented as implemented until their source and tests are restored.

## First-class app behavior

1. Mora discovers Potreby through `federation/mora-workbenches.v1.json` and the native launcher manifest.
2. The app appears as `Potreby` in `Games` and is launched only after an explicit user action.
3. The executable and working directory must resolve inside the installed application package.
4. Launch uses the native desktop process API (`QProcess`) with fixed manifest arguments. No shell, elevation, driver installation or implicit auto-start is allowed.
5. Potreby runs in its own process and window. Closing or crashing the game must not terminate Mora or the desktop shell.
6. Profile and match data are scoped to the current user. They are never written into the kernel image, shared system directories or another user's home.
7. Music and SFX, when restored, remain Potreby-owned content in user space; they are not part of DAK's global system audio pack.

## Runtime package contract

| Item | Recovered Linux/X11 build |
|---|---|
| Application ID | `potreby` |
| Display name | `Potreby` |
| Mora category | `Games` |
| Executable | `projects/potreby/release/bin/potreby` |
| Working directory | `projects/potreby` |
| Build system | CMake 3.20+ |
| Language | C++20 |
| Display/input backend | X11 |
| User data | `$XDG_DATA_HOME/potreby` or `$HOME/.local/share/potreby` |
| Privilege | unprivileged user process |
| Network | not required by this baseline |

The app is registered and buildable from source. The catalog keeps state `needs-build` while the binary is absent and becomes `ready` only when the package-contained executable exists and the working directory is valid. The catalog test now verifies both lifecycle states instead of permanently expecting a missing binary.

Only the Unix/Linux launcher is declared for this recovered build. Windows and macOS are not advertised until native platform backends, builds and runtime tests exist.

## Build and verification

From the repository root:

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build/potreby --parallel --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package
ctest --test-dir build/potreby --output-on-failure -R 'dak-potreby|dak-game-engine-core'
```

The build writes the launchable executable to `projects/potreby/release/bin/potreby`. The project's workflow builds with GCC and Clang, runs CTest and checks that the X11 window can open under Xvfb.

## Key art and custom fighter production boundary

A static key-art composite and the 90-sheet visual ModKit are recorded in `assets/artwork/visual-modkit-release.v1.json`. The workbook supplies eight visual concept profiles; these are not automatically additional playable fighters. The composite is static and must not be consumed as a sprite atlas. The full-size PNG, XLSX and ZIP are delivered separately and are not in the repository tree in this increment.

Ivan and Mora are the requested custom fighter identities for the next roster increment. The recovered 0.2.0 source executable still contains its original 16-fighter roster, so Ivan/Mora are not yet selectable in that binary. Their implementation gate requires individual sprite atlases, frame sequences, pivot and collision metadata, move/frame data, combat integration, HUD portraits and tests.

## Game behavior preserved

The recovered code keeps the fighting-game identity and playable loop: 16 fighters, nine arenas, arcade/story, local versus, training, fighter gallery, tactical input planning, deterministic combat resolution and procedural presentation. The recovered 0.2.0 resolver is authoritative for this source baseline.

Do not silently retrofit the generic DAK fixed-step world loop into the combat resolver. The documented 0.78-second cell cadence is a game rule of the historical implementation, not a claim of frame-accurate 60/120 Hz rollback simulation.

## User data and migration

New profile data is stored in `$XDG_DATA_HOME/potreby`, or `$HOME/.local/share/potreby` when `XDG_DATA_HOME` is unset. At first launch, the app copies a known legacy `ponble/profile.dat` only when no Potreby profile exists. It preserves the old file and never overwrites an existing Potreby profile.

## Relationship to DAK kernel and Mora host desktop

Potreby is a normal native **user-space desktop application** running under the available host display environment. Mora owns app discovery, package boundaries and launch intent. The DAK kernel is an experimental OS foundation and does not yet provide a complete production user process, graphics compositor, GPU, input, audio or game-session stack.

This integration therefore does not claim direct kernel rendering, kernel audio, native GPU submission, gamepad service routing, a privileged game session or a bootable game shell. Those capabilities require separately implemented and tested DAK services.

## Upgrade path

- Restore the complete 0.5.0-alpha source tree, generated fighter/arena data and exact replay/test schemas.
- Reintegrate Stamina, Momentum, Overdrive, Dodge, Parry, Perfect Guard, Clash, arena hazards and replay v2 under regression tests.
- Restore and hash-verify Inkbound sprites, arena art, original MP3 tracks and PCM16 WAV effects; keep all of them inside the game package.
- Add native audio and controller adapters with safe fallback when a provider is unavailable.
- Add Combat Lab with truthful frame/action data, hitbox inspection, input history, replay seek/takeover and deterministic training fixtures.
- Add online modes and rollback only after deterministic simulation, transport security, replay compatibility and network tests exist.
- Add Windows/macOS only after real builds and platform smoke tests.
- Promote kernel-backed integration only after DAK's process isolation, compositor, input, audio and capability services are independently implemented and validated.

## Non-claims

This recovered increment is not the complete 0.5.0-alpha feature set, not online/rollback-ready, not a Windows/macOS release, not a kernel-mode game and not a production-certified competitive build.


## HopeYouRise decision-policy integration

The optional HopeYouRise adapter is compiled into `dak_potreby_combat` from a pinned Apache-2.0 C17 source snapshot. It is a CPU decision provider only and does not create a second world or replace the Potreby resolver.

The host may create one `PotrebyHyrAiAgent` for the CPU-controlled player and call `potreby_hyr_ai_submit()` once per `PotrebyMatch.step_index`. The function validates match generation and step order, evaluates the deterministic policy and queues only an existing Potreby button mask. Anti-repeat memory is committed only after the Potreby input queue accepts the sequence.

Accepted AI inputs are ordinary Potreby inputs and should be recorded through the existing replay recorder. The policy makes no device, filesystem, process or network calls. Dodge does not grant invulnerability, Slide/jump physics are not added, and no stamina meter or online feature is introduced.

The fighter presentation map binds HYR animation concepts to DAK Animation/Render APIs and the abstract AXIS-7 / LOOM-3 art direction. This is authoring metadata only; raster atlases and clip data are not included.



## HopeYouRise full engine runtime

The native Potreby entrypoint is `host/qt/hyr_main.cpp`, built as `potreby_native`. It links the C17 combat and HYR runtime libraries. The Qt host obtains a 60 Hz tick budget from HYR, submits human or CPU input through the normal Potreby queue, calls `potreby_match_step()` for each due tick, synchronizes the authoritative fighter snapshot into the HYR world and presents the HYR software-rendered ARGB8888 stage surface.

The **C** key switches player two between local keyboard input and the HopeYouRise Duelist CPU. The CPU uses the same Potreby button mask and queue as human input; it does not bypass combat state, collision confirmation or replay boundaries.

The engine library supplies the HYR 2D world, generation-checked entity lifecycle, Q16.16 transforms, AABB candidate pairs, canonical world hash, software fallback, sprite-atlas renderer and deterministic animation clip player. The public integration header is `potreby/hyr_engine.h`.

HYR collision candidates are broad-phase diagnostics only, and the HYR world is a render/query projection, not a second combat authority. The native host currently uses software pushbox rendering. Authored sprite atlases and a native GPU backend remain separate release gates. See `docs/HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md`.
