# Potreby native host — status 0.7.0

## Playable host

- C++20/X11 executable, built with CMake and libpng.
- 15 selectable fighters; the additional 15 fighter profiles remain in the gallery as reserve concepts.
- 22 arenas, including the 13-stage Final Ray Zone extension.
- Arcade story, local versus, training and fighter gallery.
- Eight-cell tactical setup: Attack, Maneuver or Mobile Guard in each cell.
- Live footwork and spacing, range-aware attacks, CPU adaptation, meter, signatures, feints, evasion, mobile guard, hitstop, slow motion, particles, flash, shake and wall-splat.
- The story advances through all 22 arenas; fighter selection and CPU opponent selection remain restricted to the 15 canonical fighters.

## Build and release checks

```sh
cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel 2
ctest --test-dir build/potreby --output-on-failure
cmake --install build/potreby --prefix build/potreby-install
build/potreby/bin/potreby --asset-audit
build/potreby/bin/potreby --self-test
```

The build places its executable and package data in the build/install trees, not in the source directory. CTest covers self-test, CLI help/version and asset audit. This commit's test status is pending the repository CI run; test definitions are not evidence of a passing run.

## Content and runtime boundary

- The 22-stage data and campaign manifests are packaged with the native host.
- Fourteen portrait crops are loaded from the portrait atlas; Shcherbaty has its authored native presentation. The 64-frame SVG animation atlases are used by the browser host, not yet by this X11 renderer.
- The 15 extra native fighter records remain archive content and are not selectable in matches.
- C++20/X11 tactical combat, the browser JavaScript combat loop and Reaper/C17 combat library remain separate execution paths. A shared authoritative state adapter and cross-host replay parity are pending.
- Confirmed target: Linux/X11. Online PvP, Windows/macOS support and rollback netcode are not claimed.
- Audio resources and Qt Multimedia dependencies are not part of this host.
