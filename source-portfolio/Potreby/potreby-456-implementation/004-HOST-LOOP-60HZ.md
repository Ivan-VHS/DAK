# Potreby — 60 Hz host-loop implementation

**Target repository:** `Ivan-VHS/Potreby`  
**Base commit inspected:** `a854edf8d08a9a5e1a73fb7b327e81b9b001b05af829ccbe3eeda05d9ce594a1`  
**Active native source:** `02-Current-Source/v0.4.0/`  
**Patch scope:** deterministic host presentation cadence and acceptance coverage.

## What this patch changes

1. Replaces the approximate `usleep(16000)` main-loop delay with a monotonic 60 Hz frame deadline using `steady_clock` and `sleep_until`.
2. Keeps combat advancement in `ProceduralCombat::advance()` and therefore keeps simulation time represented as integer 60 Hz ticks. Rendering cadence no longer defines the combat clock.
3. Moves shake, hit-flash and particle integration out of `drawFight()` and into the frame update. `drawFight()` becomes a read-only presentation pass for those effects, so repeated redraws cannot accelerate or slow an effect.
4. Scales transient effects by elapsed time and the existing slow-motion factor. The behavior is now tied to elapsed time, not to the number of draw calls.
5. Adds a headless cadence test comparing 60 host updates with 60 explicit simulation ticks and a second test comparing 30 Hz updates with the same 60-tick state.
6. Adds a dedicated CI workflow that builds the active native game, runs CTest, validates authoritative data and invokes the repository audit already documented by the project README.

## Apply

From the root of a clean `Ivan-VHS/Potreby` checkout at the inspected base revision:

```sh
git apply --check 0001-fix-60hz-host-loop-and-render-purity.patch
git apply 0001-fix-60hz-host-loop-and-render-purity.patch
git apply --check 0002-wire-host-clock-tests.patch
git apply 0002-wire-host-clock-tests.patch
git apply --check 0003-host-loop-ci-and-audit.patch
git apply 0003-host-loop-ci-and-audit.patch
```

The patches are ordered. Apply them from the same directory where the three patch files are saved.

## Verify

```sh
cmake -S 02-Current-Source/v0.4.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
python3 tools/validate_data.py
python3 tools/repository_audit.py --check
git diff --check
```

The new cadence tests compare simulation state and the event stream, not screenshots or wall-clock timing. The host loop remains a 60 Hz presentation scheduler; `ProceduralCombat` remains the authority for fixed combat ticks.

## Boundaries

- This patch does not replace the current eight-cell / fifteen-procedure game loop.
- It does not claim Reaper runtime integration or DAK desktop acceptance.
- It does not add audio production code to Potreby; the repository's content policy continues to keep audio-production modules out of this game.
- It does not delete or rename historical archives.
- It does not certify visual quality at 8K, Windows/macOS support, performance on physical hardware or balance from human playtests.

## Upload status

The connected GitHub API began returning HTTP 403 rate-limit responses during this session, including on branch creation. The patch is therefore packaged locally and **has not been pushed or opened as a pull request**. No remote change is claimed.
