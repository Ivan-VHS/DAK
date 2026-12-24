# Game ecosystem audit — 2026-12-22

## Scope and evidence

This audit covers the game implementations and host/runtime boundaries found in the default branches of `Ivan-VHS/DAK` and `Ivan-VHS/Reaper`. The wider Ivan-VHS repository set was also scanned for dedicated game source trees; the primary game implementations located in this pass are the titles listed below. Shared engine contributions are recorded under DAK and HYR rather than counted as additional games.

The audit distinguishes **source present**, **tests described or authored**, **CI result observed**, and **launchable from Illidia**. A merged pull request is not proof that the resulting game is installable, visually qualified, or playable on every target. No new game is marked launchable in the catalogue.

## Executive assessment

The portfolio already has substantial deterministic simulation and engine work. The main modernization gap is not a lack of architecture; it is the distance between implemented game logic and a qualified end-to-end player experience:

1. Several game projects have real source code, but launcher and runtime integration is incomplete.
2. The shared DAK renderer has useful atlas, animation-timeline, batching, alpha/sampler and render-graph contracts, but those contracts do not by themselves prove a working GPU backend or final rendered output.
3. Potreby has a strong live-tactical combat increment, yet its native C++ host and Reaper ruleset remain separate execution paths.
4. The Arcade DX pack is externally hosted C#/.NET, not a DAK-native runtime. Keep that boundary explicit until a managed runtime, sandbox, input, rendering and conformance adapter is qualified.
5. The source catalogue was stale: PRs #659, #663 and #646 are already merged, while ORBITAL BREACH has source and headless-core test projects in the repository. The catalogue now describes those facts without claiming launch readiness.

## Per-game findings

| Game | What is present | Main gaps before a modern release |
|---|---|---|
| **Potreby 0.6.0** | 15 fighter identities, 9 arenas, 8-cell live tactical round, Attack / Maneuver / Mobile Guard, continuous movement, adaptive CPU, hitstop and combat VFX. Native C++20/X11 host and Reaper 60 Hz ruleset both exist. | A versioned authority adapter still needs to unify the two execution paths. Full production animation sheets, complete asset streaming/GPU presentation, golden screenshot regression, target-hardware p50/p95/p99 frame-time evidence, and full replay/rollback/online qualification remain open. Keep the canonical 15-fighter roster and stable IDs intact. |
| **Pendulum Latch DX** | Part of the three-game Arcade DX source pack; deterministic C11 core contract, bounded frame input/state, snapshot API and external C# host contract. | Managed test and Windows host qualification must be verified from CI. There is no DAK-native CLR runtime or Illidia launch path. Release packaging, input-device/focus testing and visual regression are separate gates. |
| **Phase Shift DX** | Same Arcade DX delivery boundary; Solid/Echo layer switching, resonance shield, FEVER pulse and Loop B inversion. | Same external-host qualification gates as the pack; add level/layer readability and color-independent cues to visual regression. |
| **Pulse Vault DX** | Same Arcade DX delivery boundary; rhythm cursor, lock cascade, anti-spam lockout and Master Lock sequence. | Same external-host qualification gates; test beat-window legibility, input latency and reduced-motion behavior against recorded seeds. |
| **Ponble 0.6.1-alpha** | Linux x86_64/X11 C++20 host wrapper, profile and Reaper launch-policy checks. The upstream source archive is about 156 MB and is handed off separately. | The MORA/Illidia catalogue does not yet start the selected process. Add explicit artifact retrieval/integrity handoff, build reproducibility and consented launch adapter; do not equate a catalogue card with a playable installation. |
| **ORBITAL BREACH** | Standalone C# project, seeded 60 Hz simulation, bounded entity arrays, OBR1 replay, procedural scene/VFX and synthesized sound cues; separate headless core tests. This PR migrates the host/core/tests to .NET 10 and makes the draft grid width-capped and centered, with the same geometry used for drawing and pointer hit-testing. | The .NET 10 host build and headless tests still need a green workflow run. High-DPI screenshot regression, results/HUD safe-area review and Illidia launch are not yet qualified. |
| **HopeYouRise / HYR** | Standalone C17 engine: caller-owned fixed-capacity world, generation-checked handles, fixed-step Q16.16 motion, AABB candidate pairs, deterministic software rectangle renderer and canonical state hash. Reaper owns combat/game policy; DAK supplies the user-space host boundary. | It remains a bounded 2D foundation, not a complete commercial engine: no rigid-body response solver, texture decoder, GPU backend, asset pipeline, audio mixer, scene serializer, editor or network/rollback runtime is claimed. Build those as staged, testable adapters rather than expanding the simulation core indiscriminately. |

## Shared engine audit

### Strong existing foundations — reuse them

- **DAK Game Engine:** fixed-step world, caller-owned memory, generation-qualified entities, monotonic bounded input queues, deterministic state digest, and render snapshots.
- **DAK animation/render API:** animation clips and timelines, validated atlas/page/frame metadata, RGBA8 and indexed assets, nearest/linear/mipmap sampler modes, premultiplied-alpha handling, sprite instances, stable sort keys and batches.
- **DAK render graph:** bounded dependency DAG with deterministic topological compilation.
- **HYR:** a compact C17 2D runtime with its own explicit limits and a software fallback renderer.
- **Reaper:** owns the game/combat decision contracts and should remain the authority for the rulesets that already depend on it.

Do not copy a second ECS, animation clock, renderer, replay serializer or combat engine into each game. Games should own their content, rules and player-facing presentation; engine and host services should be consumed through versioned contracts.

### Production gaps common to the portfolio

1. **Visual evidence:** add deterministic screenshot baselines for title/menu, gameplay, pause, damage/impact, results and each critical HUD state. Capture at more than one resolution and device scale. A successful compile is not a visual-regression pass.
2. **Responsive composition:** define safe areas, minimum window sizes, resize behavior and text/layout constraints. Validate 16:9, 16:10, 4:3, ultrawide and narrow/mobile viewports where the target supports them.
3. **Input quality:** normalize keyboard, mouse and controller events; support remapping, device hotplug, focus loss/recovery and clear prompts for the active device. Measure input-to-visible-response latency.
4. **Accessibility:** support text scaling, high-contrast alternatives, color-independent status cues, configurable shake/flash intensity, reduced motion and readable pause/hold states.
5. **Performance:** measure cold start, asset-load stalls, frame pacing and p50/p95/p99 CPU/GPU frame time on declared reference hardware. Keep simulation deterministic and avoid allocation/locking in hot paths.
6. **Assets:** validate atlas bounds, pivots, palette IDs, alpha mode, mip safety and missing-resource fallback once at load/refresh. Separate content IDs from file paths and make package manifests reproducible.
7. **Persistence/replay:** version save and replay formats, validate lengths and checksums before applying state, test interrupted writes and keep replay hashes independent from memory padding.
8. **Launcher integration:** catalogue, install plan, runtime selection, launch confirmation, process lifecycle and result reporting must be distinct states. Never show a game as playable merely because its source is catalogued.
9. **Release discipline:** one supported framework/SDK baseline per game, clean Release builds, headless tests, host smoke tests, artifact hashes, package installation tests and rollback/recovery checks.

## Shared visual direction

Use the shared Future Luminous Functionalism language for the menus, HUD containers, settings and launcher surfaces: clear depth, controlled material response, tactile controls and restrained motion. Do **not** flatten every game into one palette or one art style. Preserve the visual identity of each title and all semantic gameplay colors; make status readable through shape, labels and motion as well as color.

For Potreby, retain the fighter-specific palette and pixel-grid discipline. For the DX games, preserve distinct mechanical motifs and high-contrast timing cues. For ORBITAL BREACH, keep the orbital/space atmosphere but make the draft, flight HUD and results scale reliably. HYR should remain a neutral engine; game identity belongs to the host game and its content.

## Audio ownership

Keep game-specific cue IDs and event timing in the game projects, but route playback and reusable DSP/mixing through the single VentuSample-owned audio implementation. ORBITAL BREACH currently has a game-local `Audio/SynthPulse.cs`; treat it as a migration candidate, not as a reason to fork another shared audio engine. Preserve the game's cue behavior through a small host-facing adapter and test it with a deterministic fake provider.

## Recommended delivery order

### P0 — correctness and qualification
- Keep the catalogue truthful and all unqualified launch targets disabled.
- Make the merged-source inventory agree with current project paths and release states.
- Run the existing native, Reaper, .NET and headless suites on the current default-branch commits; publish actual workflow results instead of inheriting PR descriptions.
- Add a clear game-by-game capability matrix to Illidia, including platform, host/runtime, install source, launch status and missing dependencies.

### P1 — visible modernization
- Add the screenshot baseline runner and reference captures to each game workflow.
- Make ORBITAL BREACH draft/results layouts responsive and test high-DPI resizing.
- Finish Potreby's approved full-body animation content, hitbox overlays and render snapshots.
- Define one controller/action mapping model and an accessibility settings contract shared by the games.

### P2 — runtime integration
- Connect Potreby's Reaper authority and native host through a versioned adapter.
- Qualify Arcade DX's .NET 10 host independently before any DAK/Illidia runtime registration.
- Complete Ponble artifact handoff and explicit user-consented host launch.
- Extend HYR only when each additional subsystem has a public ABI, deterministic tests and a host provider.

## Evidence references

- [Potreby v0.6.0 merge — PR #659](https://github.com/Ivan-VHS/DAK/pull/659)
- [Arcade DX Triple Pack merge — PR #663](https://github.com/Ivan-VHS/DAK/pull/663)
- [Ponble host integration — PR #646](https://github.com/Ivan-VHS/DAK/pull/646)
- [Potreby source and status](https://github.com/Ivan-VHS/DAK/tree/main/projects/potreby)
- [Arcade DX runtime contract](https://github.com/Ivan-VHS/DAK/blob/main/docs/ARCADE1B_DX_INTEGRATION.md)
- [ORBITAL BREACH source](https://github.com/Ivan-VHS/DAK/tree/main/projects/orbital-breach)
- [Raylib-cs 8.1.0 .NET 10 target](https://www.nuget.org/packages/Raylib-cs/8.1.0)
- [Ponble host profile](https://github.com/Ivan-VHS/DAK/tree/main/projects/ponble)
- [DAK game engine headers](https://github.com/Ivan-VHS/DAK/tree/main/include/dak/game)
- [HYR engine](https://github.com/Ivan-VHS/Reaper/tree/main/hyr)
- [HYR architecture and maturity](https://github.com/Ivan-VHS/Reaper/blob/main/hyr/docs/ARCHITECTURE_V1.md)
