# Potreby — DAK integration v1

## Product and source ownership

Potreby is the fighting game in DAK's **Games** category. Product canon, upstream source history and the current source bundle live in `Ivan-VHS/Potreby`. DAK pins that source in `federation/potreby-source.v1.json` and exposes it to Illidia through `apps/potreby/illidia-entry.v1.json`.

DAK owns the operating-system integration, the combat/engine adapters under `projects/potreby`, the app package contract and its runtime policy. The upstream repository is kept as an immutable external source reference because it uses SHA-256 Git object IDs; the DAK superproject uses SHA-1 IDs. Do not manufacture a mixed-format Git submodule pointer or copy the upstream repository into another mutable source tree.

## Runtime ownership

- **Potreby** owns the game identity, fighter/gameplay data, game-specific assets and user progress.
- **DAK C17** owns the integrated deterministic combat library and its public contracts.
- **HopeYouRise** provides the bounded game-engine presentation/runtime components linked by the DAK Potreby host.
- **Mora** owns game catalogue presentation and the user-facing application panel.
- **Illidia** owns local game-library registration, executable inspection, digest approval and explicit user-space process launch.
- **Reaper** supplies the policy-language integration where the existing DAK project consumes it.
- **Pytyliki/device services** remain separate providers for qualified host/device mechanisms; Potreby receives no privileged kernel or driver authority.

## Existing DAK targets

The current DAK project contains:

- `dak_potreby_combat`: C17 combat and replay runtime;
- `dak_potreby_hyr_engine`: C17 HopeYouRise engine/presentation adapter;
- `potreby_native`: optional Qt 6 native app host, enabled with `POTREBY_BUILD_NATIVE=ON`;
- CTest targets for combat, round director, AI, HopeYouRise adapter and the native host smoke path;
- the `potreby-package` target for the declared libraries and metadata.

Potreby remains a normal unprivileged user-space application. Its native host must be built before there is a game executable for Illidia to register. The package target and a metadata manifest are not themselves proof that an executable exists.

## Illidia registration and launch

The versioned first-party entry is `apps/potreby/illidia-entry.v1.json`. It names the authoritative source commit, DAK project path, CMake target, expected executable locations and the exact configure/build/test argument vectors.

From a DAK checkout:

~~~sh
dak illidia catalog
dak illidia build-potreby
dak illidia register-potreby
dak illidia inspect potreby
dak illidia launch potreby --confirm-unverified
~~~

The build/registration commands are explicit. Catalog discovery does not build or start the game. Illidia launches the executable only after local digest approval and uses a literal process argument vector without a shell. The game runs with the current user's privileges; no kernel module, driver install, elevation or automatic service change is involved.

The current native host requires CMake, a C17/C++17 toolchain and Qt 6.4 Widgets/Multimedia. The exact platform remains bounded by the native host and its dependencies. A Windows build is not advertised as supported solely because Illidia can launch arbitrary PE files on Windows.

## Honest maturity boundary

Potreby's combat/engine targets and native host build contracts are separate from final production art, GPU acceleration, controller routing, audio integration, cloud save, online play and rollback networking. None of those capabilities should be inferred from the presence of an Illidia catalog entry or a successful process start.

## Verification

~~~sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby_native --parallel 2
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
python -m unittest discover -s tests -p "test_illidia.py" -v
~~~

Build and test results must be recorded from the actual host/CI run. A catalog manifest, pinned source reference or dry-run launch plan is not executable evidence.
