# HopeYouRise engine integration for Potreby

## Intent

HopeYouRise is used as an engine technology stack, not merely as a source of CPU decisions. Potreby consumes the native HYR runtime, the deterministic combat policy and the sprite-presentation path through explicit C17 adapters.

The pinned upstream revision is \`dbb58c87842de138f8ffad817e0806491649899b\` in \`Ivan-VHS/Reaper\`. Source code, presentation shim, Apache-2.0 license and provenance are vendored in \`projects/potreby/vendor/hope_you_rise/\`.

## Runtime modules used by Potreby

| HopeYouRise technology | Potreby integration |
|---|---|
| Caller-owned fixed-capacity world | \`PotrebyHyrEngine\` holds a bounded HYR world and two generation-checked fighter entities |
| Fixed-step accumulator | HYR provides the 60 Hz tick budget returned by \`potreby_hyr_engine_advance_clock()\` |
| Q16.16 transforms and velocity representation | Potreby fighter positions and pushboxes are projected into HYR Q16.16 world coordinates |
| Layer-masked AABB candidate pairs | HYR provides a broad-phase/debug query for the two fighter pushboxes |
| Canonical field-by-field state hash | A stable hash is emitted for the synchronized HYR world projection |
| ARGB8888 software renderer | CPU rectangle fallback for a host-owned render surface |
| Sprite-atlas renderer | Nearest-neighbour ARGB8888 atlas rendering, pivots, facing flips, tint, clipping and stable layer/slot/generation ordering |
| Animation clip player | Fixed-tick frame transitions and caller-buffered animation events with capacity preflight |
| HopeYouRise combat decision policy | Three local CPU styles; actions are translated into Potreby's ordinary input mask |

The presentation source in the upstream revision referred to combat-view types not exported by its combat header. The vendored presentation header adds a small, documented compatibility view type so that the native renderer has a complete, self-contained C ABI in Potreby.

## Frame ownership

The HYR runtime is the host's fixed-step clock and a synchronized world/render projection. Potreby remains the authoritative fighter and match simulation. The HYR world is not advanced to produce a second set of fighter positions; after each successful Potreby step the host synchronizes the two current fighter snapshots into HYR.

This gives a single authority chain:

1. The host gathers input and asks HYR for the number of due fixed ticks.
2. For each due tick, the host submits human/CPU input through Potreby's normal input queue and calls \`potreby_match_step()\`.
3. The host calls \`potreby_hyr_engine_sync_match()\` to refresh the HYR fighter entities from the new Potreby snapshot.
4. The host consumes HYR broad-phase pairs and the canonical world hash for diagnostics.
5. The host renders using either HYR's software rectangle fallback or the HYR sprite-atlas presentation renderer.
6. The host presents the completed surface. HYR does not create windows or touch display devices.

Example:

\`\`\`c
PotrebyHyrEngine engine;
PotrebyHyrEngineReport report;

potreby_hyr_engine_init(&engine, UINT64_C(0x504F5452454259));

if (potreby_hyr_engine_advance_clock(
        &engine, elapsed_ns, 8U, &report) == POTREBY_HYR_ENGINE_OK) {
    for (uint32_t tick = 0U; tick < report.clock.steps; ++tick) {
        /* Submit human input and optional potreby_hyr_ai_submit() here. */
        if (potreby_match_step(&match) != POTREBY_OK) {
            break;
        }
        (void)potreby_hyr_engine_sync_match(&engine, &match, NULL);
    }
}

/* CPU fallback renderer; the host owns this memory and presents it. */
(void)potreby_hyr_engine_render_software(&engine, surface, camera, clear_argb);
\`\`\`

The host must process every returned step in order. HYR's accumulator caps frame delta and backlog, and the caller chooses a bounded substep budget. If the budget is exhausted, the report exposes backlog ticks rather than silently skipping them.

## Animation and atlas use

The host creates one \`PotrebyHyrAnimationTrack\` per fighter with caller-owned decoded ARGB8888 atlas pixels and an immutable \`HyrPresentationClip\`. Advance tracks by the number of successful authoritative Potreby ticks, not by wall-clock render frames.

\`potreby_hyr_animation_track_advance()\` preserves the upstream atomic event contract: it first calculates the required event capacity. When the event buffer is too small, it returns \`POTREBY_HYR_ENGINE_BUFFER_TOO_SMALL\` without advancing the animation cursor. The caller resizes its event buffer and retries the same tick interval.

\`potreby_hyr_engine_render_atlas()\` projects the current Potreby fighter positions/facing into HYR presentation views and renders the selected clip frames with nearest-neighbour sampling and straight-alpha ARGB8888 composition.

## Combat policy boundary

HopeYouRise decision policy chooses the next action; its three profiles are Aggressor, Duelist and Breaker. It uses Q16.16 range evaluation, attack telegraph response, recovery punish selection and anti-repeat memory.

The adapter submits only the existing Potreby button mask. Potreby continues to own attack startup/active/recovery, hitboxes, hurtboxes, pushboxes, collision confirmation, damage, stun, hitstop, round state and replay evidence. HYR AABB pairs are broad-phase/debug evidence only; they are not trusted contact confirmation and do not apply damage.

The current translation remains conservative:
- Dodge means a directional input and grants no invulnerability frames.
- Slide is disabled because Potreby has no slide posture.
- Feint currently submits no input.
- Block uses the existing Guard input.
- Ability maps to the existing Special move.
- No stamina meter or hidden gameplay resource is added.


## Offline and native host

Potreby remains fully offline. The HYR runtime itself performs no network, matchmaking, remote-AI, privileged-device, filesystem or GPU submission operations. The Qt host owns keyboard input, window/surface lifecycle and presentation.

The current native entrypoint is `host/qt/hyr_main.cpp`, built as `potreby_native`. It uses HYR's 60 Hz fixed-step accumulator, submits every due input through the Potreby input queue, advances the authoritative Potreby match and synchronizes both fighters into the HYR world projection. HYR's ARGB8888 software renderer draws the stage surface. Press **C** to switch player two between a local human and the HopeYouRise Duelist CPU.

The live host currently draws HYR software-rendered pushbox shapes. The sprite-atlas renderer and animation clip/event player are available through `PotrebyHyrAnimationTrack`, but approved fighter atlases and host-side atlas selection are still separate content gates. No GPU backend is claimed.

## Build and verification

Install Qt 6 Widgets and a C++17 compiler for the native window target, then configure from the DAK repository root:

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```

For headless GCC/Clang qualification, set `POTREBY_BUILD_NATIVE=OFF`; the complete C17 combat and HYR runtime test targets remain available.

The CMake project exposes `dak_potreby_combat` and `dak_potreby_hyr_engine` separately. The package target includes both static libraries, the versioned adapter profile/schema and the upstream license/provenance.
