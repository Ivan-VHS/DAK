# Ponble × Duck host-game integration

**Game:** Ponble 0.6.1-alpha  
**Duck repository:** `Ivan-VHS/DAK`  
**Integration contract:** `dak.ponble-host-profile/v1`  
**Current boundary:** optional Linux x86_64 / X11 user-space game

Ponble is kept as its own native C++20 game. Duck owns the desktop/game catalogue and the future launcher boundary; Reaper owns pure, deterministic combat and launch-policy validation. The integration does not move X11, audio playback, game rendering or arbitrary process execution into the kernel.

## Source package

The inspected source archive is `Ponble_Source_0.6.1.zip`. Its SHA-256 is:

```text
c110102a34326f4ea798545d8d1ee2ba01dba81f689064dfd4dd1bb021235cba
```

The archive is 155,753,755 bytes (178 archive entries, 163 files). It is deliberately not committed as one Git blob because it exceeds GitHub's regular 100 MB file limit and contains a large asset bundle. Keep the original archive intact in a release/artifact store. Do not silently omit sprites, licensed notices, audio files or replay schemas.

For a local source build, unpack the archive so that the upstream `CMakeLists.txt` is at:

```text
projects/ponble/vendor/ponble-0.6.1/CMakeLists.txt
```

On Linux x86_64 with X11 development files, CMake 3.16+, C11/C++20 compilers and Python 3.8+:

```sh
cmake -S projects/ponble -B build/ponble -DCMAKE_BUILD_TYPE=Release
cmake --build build/ponble --target ponble --parallel
ctest --test-dir build/ponble --output-on-failure
```

To disable upstream tests, configure with `-DDAK_PONBLE_BUILD_TESTS=OFF`. To use a source tree stored elsewhere, set `-DPONBLE_UPSTREAM_SOURCE_DIR=/absolute/path/to/ponble`.

The wrapper is isolated from Duck's root C11 build. It does not change the root project's language standard, default targets or boot image.

## Reaper integration

- `policy/specs/gaming/ponble_host_profile_v1.rpr` validates a known host profile and a launch request.
- `policy/tests/ponble_host_profile_v1.rpr` covers valid, unconfirmed, shell-based, elevated and argument-bearing requests.
- Reaper's `stdlib/ponble_combat.rpr` provides game-specific pure combat rules and corresponding tree-walk/VM tests in the Reaper repository.

Policy output is validation data only. Duck revalidates process identity, path, user-session ownership, capabilities and consent in its native host service before any future process creation.

## MORA / Illidia registration

Ponble is registered as an optional game entry under Illidia's game domain. The current MORA shell can display catalogue entries, but the present Qt host shell does not yet wire a selected catalogue row to a game process. The manifest therefore marks `launcher_adapter: pending`; this change does not claim click-to-launch is implemented.

## Current non-claims

- No kernel-launched game process or DAK compositor integration.
- No native Duck graphics, input or audio driver integration.
- No Proton/Wine compatibility claim; the upstream profile requires Linux/X11.
- No automatic installation, elevation, shell command, network or background process.
- No claim that Reaper replaces the native C++20 combat resolver.
