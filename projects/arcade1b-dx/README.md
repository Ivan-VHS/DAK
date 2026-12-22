# ARCADE1B-DX · Quick Play

Three small standalone arcade games built on the existing DAK C11 Arcade1B deterministic core. Each game has one primary action: Space or left mouse click. The three games are separate native applications, not modes hidden behind a launcher.

## Games

| Executable | Core mode | One-button loop |
|---|---|---|
| `pendulum_latch.exe` | Pendulum Latch | Hold Space briefly to build momentum, then make a short tap and release as the weight crosses the timing gate. |
| `phase_shift.exe` | Phase Shift | Tap to switch lanes before the incoming barrier; holding briefly activates a phase ghost. |
| `pulse_vault.exe` | Pulse Vault | Tap on the beat; four clean latches open each seal, and three seals open the vault. |

All games use the same deterministic 60 Hz C11 core in `src/arcade1b.c`. Each executable owns only its presentation, input edge collection and mode-specific hazard clock. Score, timing state, phases, combo, lockout, seeded state and snapshot validation remain in the C core.

## Controls

- **Space / left mouse click** — the game action.
- **P** — pause and resume.
- **R** — restart the run.
- The first Space press starts the run; it is not consumed as a gameplay move.

The games need no account, internet connection, external game assets or runtime services. Personal best scores are stored locally through Qt settings in the current user profile.

## Build

Requirements: CMake 3.21+, C11/C++17 compilers and Qt 6.4+ Widgets.

```sh
cmake -S projects/arcade1b-dx/native -B build/arcade1b -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/arcade1b --config Release --parallel
ctest --test-dir build/arcade1b -C Release --output-on-failure
```

Standalone targets:

```sh
cmake --build build/arcade1b --config Release --target pendulum_latch
cmake --build build/arcade1b --config Release --target phase_shift
cmake --build build/arcade1b --config Release --target pulse_vault
```

Each executable supports `--self-test`. The tests cover the shared C core, deterministic snapshot/digest behavior and a headless startup smoke test for all three native apps.

## Windows release bundles

The `Arcade1B Quick Games` GitHub Actions workflow builds three separate Windows x64 folders and deploys their Qt runtime dependencies with `windeployqt`. The downloadable artifacts are named:

- `Pendulum-Latch-Windows-x64`
- `Phase-Shift-Windows-x64`
- `Pulse-Vault-Windows-x64`

Each bundle includes its executable, required Qt runtime files, controls and SHA-256 checksum. No Qt SDK is required on the target machine.

## Licensing and third-party boundaries

The DAK repository currently states that no public reuse license has been granted for its original content. These build instructions do not change that status or grant redistribution rights. Qt remains subject to its own license and notice requirements; the applications dynamically use Qt rather than statically linking it. See `THIRD_PARTY_NOTICES.md` in each release bundle.
