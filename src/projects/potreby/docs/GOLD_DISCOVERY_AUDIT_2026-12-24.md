# Potreby GOLD Discovery Audit — 2026-12-24

**Scope:** only the Potreby fighting game under `projects/potreby/` and its directly connected DAK schemas, visual contracts and CI workflows. This is Step 1 (Discovery), not a GOLD release declaration.

**Audited ref:** `main` at `178f1f66fa932e60343a632f1c4ddc54793906e6` (2026-12-23 19:49:57 UTC).

## 1. Executive finding

Potreby is a substantial, build-wired prototype rather than an empty shell. The current source contains a C17 fixed-step 60 Hz combat library, a 15-fighter static roster, seeded random state, input buffering, basic hit/block resolution, round adjudication, deterministic digesting, a versioned replay serializer, CPU decision logic, a procedural round director, a HYR presentation adapter, a Qt host and several native test targets.

It is **not GOLD-ready**. The most significant gaps are not cosmetic:

1. Replay validation accepts only two of the 15 roster IDs.
2. The declared source-of-truth in project metadata points to Reaper files that are not present in the active source tree; the active CMake build instead compiles C17 sources.
3. The current combat state machine and collision model are a deliberately small ground-based subset, not the requested full fighting-game model.
4. The active native host is not the complete Arcade / Versus / Training / Replay loop described by the desired release contract.
5. All 15 production sprite entries are still marked as awaiting source art. The latest checked-in atlas material is preview-only, not runtime art.
6. The DAK visual contract currently tracks 100 visual rules with partial metadata/manual coverage; the requested 123-rule executable atlas gate is not present in the discovered Potreby paths.
7. There is a product-contract conflict: the existing POTREBY_CANON describes a tactical duel with sequentially resolved intentions, while this new engineering brief asks for a frame-accurate, real-time action-fighting FSM. These must become one canonical ruleset, not two competing modes/runtimes.

No local compiler/build/test was run in this audit. GitHub workflow definitions and the latest commit's workflow state were inspected; the Potreby-specific workflows were queued at the time of the final check, with no completed result available.

## 2. Repository map

Primary implementation:
- `projects/potreby/src/combat.c` — active combat simulation.
- `projects/potreby/src/replay.c` — replay serialization, validation and playback.
- `projects/potreby/src/hyr_ai.c` — CPU decision adapter.
- `projects/potreby/src/round_director.c` — deterministic procedural round/beat planning.
- `projects/potreby/src/hyr_engine.c` — projection into HYR world and presentation services.
- `projects/potreby/include/potreby/` — active C APIs and public structs.
- `projects/potreby/data/fighters.v1.json`, `arenas.v1.json`, `round-profile.v1.json`, `procedural-rounds.v1.json` — versioned game data.
- `projects/potreby/assets/` — manifests, voice bank and concept artwork references.
- `projects/potreby/host/qt/hyr_main.cpp` — native host selected by the active CMake target.
- `projects/potreby/tests/` — native C tests for combat, AI, engine, RNG and round director.
- `projects/potreby/vendor/hope_you_rise/` — vendored C17 engine/presentation implementation.

Connected contracts:
- `schemas/dak.potreby-combat.v1.schema.json`
- `schemas/dak.potreby-visual-profile.v1.schema.json`
- `apps/potreby/visual/profile.v1.json`
- `apps/potreby/visual/rule-coverage.v1.json`
- `apps/potreby/visual/standard.v1.ru.md`
- `.github/workflows/potreby-check.yml`
- `.github/workflows/potreby-native.yml`
- `.github/workflows/dak-potreby-visual-standard.yml`

Historical / compatibility material that must not be mistaken for the active runtime:
- `projects/potreby/unpacked-source-v0.5.0/`
- `projects/potreby/source-package-v0.3.0.tar.xz`, `source-package-v0.4.0.tar.xz`, and `source-package-v0.5.0.tar.xz.b64`
- `projects/potreby/source/potreby-0.2.0-recovered.tar.gz`
- `projects/potreby/gdd-core/` (its combat profile explicitly identifies itself as a compatibility simulation, not the active host ruleset)
- `projects/potreby/host/qt/main.cpp` (not selected by the active native CMake target).

## 3. Readiness matrix

| Area | Evidence in current tree | Discovery status | GOLD gap |
|---|---|---|---|
| Build / module boundaries | C17 static combat and HYR targets; optional Qt 6 host; package target | Present | Local clean Release build and reproducibility not verified in this audit |
| 60 Hz simulation | Fixed 60 Hz constants; integer frame counters; host-step vs logical-frame separation during hitstop | Partial / implemented subset | Broader combat state and timing contract absent |
| Determinism | PCG32 seed/state; integer combat core; state digest; replay step checks | Partial | Digest omits configuration fields that affect simulation; cross-compiler/platform bit identity not proven |
| Fighter FSM | IDLE, STARTUP, ACTIVE, RECOVERY, HITSTUN, BLOCKSTUN, KO | Incomplete | No crouch, jump phases, dash, throw, parry, armor, knockdown, wakeup, stun/dizzy, super states |
| Movement / physics | Integer X position, facing, walk, arena clamp, horizontal pushbox separation | Incomplete | No Y axis, gravity, jump, air control, wall splat/bounce, mass/status-aware push resolution |
| Hit detection | One hitbox and one hurtbox per fighter; overlap test; one hit per active window | Incomplete | No multiple body boxes, collision priority, hit IDs, multi-hit, sweep/CCD, projectile path |
| Damage / combo | Basic combo counter, 10% reduction per prior hit to a 50% floor, chip, hitstop, hitstun/blockstun | Partial | No starter scaling, gravity decay, meter economy, counter/punish rules, burst, throws/tech |
| Input | 16-slot buffer, 12-frame window constant, edge-triggered attack queue, left/right/guard | Partial | No motion parser, SOCD policy, charge/negative edge, controller adapters, remappable device layer |
| Replay | Version 1 LE format, CRC32, ordered input/step/round events, state digest | Partial / blocker | Only Ivan/Mora accepted; no config hash or director decisions; no save-state/rollback contract |
| CPU | Aggressor/Duelist/Breaker behavior, deterministic decision tests | Partial | Limited behavior surface; no reviewed multi-level reaction/matchup acceptance |
| Round director | Seeded beat planner and bounded playback into input queue | Present as subsystem | Not integrated into replay event stream; not equivalent to the canonical fighting resolver |
| Game modes / UI | Native Qt fighter selection and offline duel host | Partial | No verified complete Title→Select→Versus/Arcade/Training→Results→Replay loop |
| Rendering | HYR software renderer, sprite-atlas/animation APIs, C++ bridge | Partial | Current host does not prove complete atlas consumption or production GPU path |
| Sprite / atlas content | Manifests and concept preview strips | Not production-ready | 15 sprites awaiting source art; preview atlas has backgrounds/captions and no frame rectangles/timing/hitboxes |
| Visual rules | DAK Potreby visual coverage manifest: 100 rules; partial metadata/manual validation | Partial | Requested 123-rule contract not found; no pixel-level/approved-art gate |
| Audio | Bundled voice-bank metadata and Qt Multimedia dependency | Partial | Full production mix graph, audio regression, device acceptance and complete sound-bank integration unverified |
| QA / soak | Unit-style C tests and sanitizer wiring; CI workflows defined | Partial | No verified 10,000+ frame soak, 500-seed campaign, fuzz/property suite, leak/allocation gate or p99 target data |
| Packaging | CMake package target, app/asset manifests, SHA-256 sidecar path | Present as build target | Clean artifact extraction and reproducible Release evidence not verified here |
| Online / rollback | Offline deterministic-local architecture | Not implemented | No transport, prediction, rollback, packet-loss/jitter/resync or inter-platform certification |

## 4. Confirmed code and contract findings

### P0 — Replay rejects 13 valid fighters

In `projects/potreby/src/replay.c`, `supported_fighter()` returns true only for `ivan` and `mora`. Both replay initialization and validation use this helper. Consequently the other 13 selectable roster members cannot create or load valid replays.

**Required correction:** validate IDs against the canonical roster source (not a second hardcoded two-ID list), preserve roster identity in replay metadata, and add round-trip tests for every roster member.

### P0 — State digest is not a complete simulation identity

The state digest hashes many runtime fields, but it does not include at least arena width, rounds-to-win configuration, or a canonical fighter/move/configuration hash. These parameters can change match behavior while the digest may still match.

**Required correction:** define a versioned canonical SimState digest that includes all deterministic state and immutable match configuration. Add tests proving that changing each behavior-affecting configuration field changes the digest.

### P0 — Active source-of-truth mismatch

`projects/potreby/project.json` points the Reaper public API, combat engine, data, CPU and campaign sources to `projects/potreby/reaper/source/*.rpr`. Those paths do not exist in the active project tree. The active CMake build compiles `src/combat.c`, `src/replay.c`, `src/round_director.c` and `src/hyr_ai.c` as C17.

The old Reaper source exists under the archived `unpacked-source-v0.5.0/reaper/source/` tree, not in the active source root. This makes the declared source-of-truth map misleading.

**Required correction:** publish one explicit runtime authority and correct the project manifest. Keep historical Reaper artifacts labelled as archive/reference unless they are deliberately reintroduced and built.

### P0 — Competing combat designs

The POTREBY_CANON product document describes a tactical duel where player intentions are planned and resolved in sequential phases. The newly supplied engineering brief requires a frame-accurate action fighter with a continuous 60 Hz state machine, airborne movement, throws, parry, hitboxes, wall logic and other real-time mechanics.

These are materially different game loops. They cannot be merged by merely expanding the current FSM.

**Working migration assumption:** the new engineering brief is the requested direction for the active Potreby fighting runtime. Retain the tactical duel design as historical/product research unless explicitly migrated into the same authoritative ruleset; do not ship two independent combat authorities.

### P1 — Static and data-driven fighter definitions diverge

The runtime fighter roster is hardcoded in `src/combat.c`, while the project declares `data/fighters.v1.json` as the roster source of truth. Older per-fighter files under `data/fighters/ivan/` and `data/fighters/mora/` contain one-move values that differ from the current roster values and appear to be legacy fragments.

**Required correction:** choose a single authoritative representation. Prefer validated JSON → deterministic generated C data or a load-time parser with schema validation; move old fragments to an explicitly labelled archive or migrate them. Never maintain parallel unvalidated frame-data values.

### P1 — Current combat model is ground-only and overlap-only

The active structs carry X position, facing, health and a single hurtbox/pushbox; each move has a single hitbox. There is no vertical position/velocity, no multiple per-frame body boxes, no hitbox priority/ID, and no swept collision. The FSM covers only seven states. This is consistent with a minimal combat slice, but not the uploaded GOLD requirements.

**Required correction:** expand the simulation contract in stages: fixed-point world units; full fighter FSM; independent movement profiles; multiple per-frame hit/hurt/grab/push boxes; hit IDs/priority; CCD/sweep; throws/tech; meter/round flow; frame-data export.

### P1 — Visual production content is still absent

The asset manifest marks all 15 body sprite keys as `awaiting_source_art`. The latest concept atlas index explicitly says preview-only, non-transparent, no defined frame rectangles/timings/hitboxes/hurtboxes and not safe to replace the approved runtime portrait atlas.

**Required correction:** do not route previews to the game renderer. Establish source-art provenance and approval, then segment/export transparent frames, define per-frame metadata and run deterministic packing/visual regression.

### P1 — The 123-rule gate is not discoverable in the active contract

The existing DAK visual coverage file declares 100 rules, with all groups described as partial metadata or manual/future pipeline coverage. Its own claim boundary says validators check metadata/declarations, not rendered pixels or art quality. The requested 123-rule executable contract is not present in the discovered Potreby project files.

There is also a pivot mismatch: the DAK visual profile uses `root-center`, while Potreby asset manifest uses `feet_center`.

**Required correction:** recover the exact approved 123-rule source before implementing it; do not invent missing 23 rules. Reconcile pivot vocabulary and have schema, exporter, runtime metadata and visual tests consume the same value.

### P1 — Active host and documented product capabilities differ

The active CMake native target compiles `host/qt/hyr_main.cpp`. The older `host/qt/main.cpp` is not the selected entrypoint. Current host source is a fighter-select/offline duel presentation path; the full game-mode loop, training debugger, replay viewer, controller support and production atlas rendering are not verified in the active host.

**Required correction:** create a host feature map and either implement each promised mode or remove claims that are not backed by a working build and acceptance tests.

### P2 — Historical and compatibility content is easy to mistake for active source

The repository contains multiple versioned archives and unpacked snapshots. `gdd-core` carries a separate combat compatibility simulation and says it is not the active host ruleset. These should remain out of the active dependency graph until intentionally reconciled.

**Required correction:** label archive/compatibility directories, define CI ownership for each, and prevent stale source trees from being compiled or treated as current game data by broad globbing.

## 5. Current dependency DAG

Observed active build direction:

DAK Game Engine → Potreby C17 combat library → Potreby replay / AI / round-director use of combat API → HYR engine projection/presentation → Qt native host.

Separate side paths:
- JSON fighter/arena/asset manifests → packaging and selected validation jobs (not proven to drive the hardcoded C fighter definitions).
- DAK visual profile/schema → Reaper/C metadata validators.
- `gdd-core` → its own independent C17 compatibility target/tests.
- `unpacked-source-v0.5.0` and source archives → historical evidence only.

## 6. Proposed target DAG for DAK_FIGHT_CONTRACT_V1

Versioned contracts (fighter, move/frame-data, input, match config, atlas, replay)  
→ one canonical data pipeline and validated immutable fighter definitions  
→ normalized input packets (keyboard/controller/SOCD/motion parser)  
→ deterministic 60 Hz simulation (FSM, physics, collision, damage, meter, round flow)  
→ complete canonical SimState snapshots and versioned state digest  
→ replay/save-state/rollback-ready event stream.

Parallel consumers:
- CPU policy → normalized input packets; it must not mutate authoritative fighter state directly.
- Render/camera/VFX/HUD ← immutable snapshots and simulation events.
- Audio ← presentation events only; it must not change simulation state or tick timing.
- Atlas pipeline → versioned compiled atlas metadata/data; it does not own combat rules.
- Tools/QA → schemas, validators, frame-data export, property/golden replay/soak/fuzz/sanitizer tests and package manifest.

## 7. Suggested target project structure

- `contracts/v1/` — versioned schemas and public ABI definitions.
- `data/` — single authoritative roster, move/frame data, arenas and match profiles.
- `sim/` — fixed-point state, FSM, movement, collision, damage, round flow and deterministic RNG.
- `net_input/` — device adapters, SOCD, command parser, charge and action buffer.
- `replay/` — versioned serialization, complete state digest, save states and later rollback integration.
- `ai/` — decision policies that emit ordinary input packets.
- `atlas_pipeline/` — image validation, segmentation/import, palette validation, deterministic packing and frame metadata.
- `render/` — camera, sprite rendering, VFX, HUD and debug overlays.
- `audio/` — presentation-only audio services, isolated from simulation.
- `tools_qa/` — CLI validators, frame-data exporter, replay runner, soak/fuzz and asset checks.
- `host/` — platform adapters and game loop.
- `tests/unit`, `tests/property`, `tests/golden`, `tests/soak`, `tests/assets`.

This is a migration destination, not a direction to move files blindly. Keep compatibility wrappers until callers and CI have been migrated.

## 8. Verification commands already defined by the project

The repository README documents a sanitizer-enabled configure/build path and a filtered CTest invocation. The native workflow separately configures the Qt host and runs the native offscreen smoke test. These are suitable starting points, but this audit did not execute them locally.

Release evidence still required:
- clean Release and RelWithDebInfo builds from a fresh checkout;
- full CTest with sanitizers and no warning regressions;
- 10,000+ deterministic steps across mirror match, corner pressure, projectile stress, throw/tech, round reset and repeated replay;
- per-roster replay round-trip;
- property tests for state hash, frame counters, arena bounds and event ordering;
- atlas validation and visual regression with approved source art;
- package extraction, SHA-256 verification and host smoke;
- performance, memory and leak measurements on declared target hardware.

## 9. ASSUMPTIONS

1. Scope is Potreby only, not the entire DAK operating-system repository.
2. The new uploaded fighting-game brief is treated as the target direction for the active runtime. Its shift from the canonical tactical duel is a migration decision and must be recorded in the next canonical game design revision.
3. Current CMake C17 sources are the active executable authority because they are what the build compiles. The Reaper source-of-truth metadata is treated as stale until corrected.
4. The active roster is 15 because that is what current project JSON, C header and tests declare. A 16th fighter is not invented in this audit.
5. The available visual contract is 100 rules. The other 23 requested rules are unknown until the approved source is found.
6. Preview art is not production artwork and is not integrated into runtime.
7. No local build was available in this audit session; CI state was queued, so no pass is claimed.

## 10. Discovery exit decision

**Discovery: completed as a source-level audit; not a runtime verification.**  
**Release status: NO-GO for GOLD / v1.0.0.**

Recommended next implementation order:
1. Freeze DAK_FIGHT_CONTRACT_V1 and publish one authoritative runtime/data source.
2. Repair replay roster support and complete SimState hashing first.
3. Add the full deterministic action-fighter FSM and physics/collision contracts behind tests.
4. Reconcile the canonical move/roster data with runtime definitions.
5. Build the actual sprite/atlas pipeline from approved source artwork.
6. Complete the host game loop and visual/audio integration.
7. Add soak/property/golden/asset/release gates and publish measured evidence.

