# Potreby — Game Engine and HopeYouRise Integration v1

**Contract:** potreby.game-engine-hyr-integration/v1  
**Product:** Potreby  
**Status:** source and architecture consolidation. Current behavior must be established by source, manifests and executed tests—not by historical workbooks alone.

## 1. Product boundary

Potreby is its own fighting game. HopeYouRise is a separate game product; HYR is the standalone engine technology. Potreby reuses selected HYR runtime and presentation facilities, but it does not become HopeYouRise and does not delegate its authoritative match state to HYR.

The current canonical source order is:

1. Potreby product canon and current source/tests.
2. DAK project implementation and versioned manifests.
3. Reaper policy contracts and engine integration contracts.
4. GDD/workbooks and roadmaps as planning sources.
5. Historical prototypes, art packs and chat extracts as provenance/archive material.

Older prototype names and snapshots remain historical material. They are not additional active game products or an instruction to restore old mechanics wholesale.

## 2. Engine and runtime ownership

| Concern | Owner | Potreby use |
|---|---|---|
| Shared DAK game services | DAK | Bounded world, entity/transform facilities, animation and host-side service contracts |
| Standalone HYR runtime | HYR C17 source, hosted by DAK | Fixed-step clock, bounded world projection, broad-phase query, state digest and software/presentation path |
| Reaper game policy | Reaper | CPU action selection, command admission, deterministic policy and integration contracts |
| Match/combat state | Potreby implementation | Fighter states, action windows, hit/hurt/push geometry, hit confirmation, damage, stun, hitstop, rounds and match replay |
| Input/window/surface/process | DAK host providers | User-space input, session, render surface and presentation through qualified adapters |
| Game content | Potreby | Fighter definitions, move data, arena data, profiles, HUD and visual assets |

Do not add a second ECS, scheduler or combat resolver to Potreby. Keep its native match state authoritative and synchronize only the required world/presentation snapshot into HYR.

## 3. Existing HYR integration in the DAK project

The implementation already exists under Ivan-VHS/DAK/projects/potreby/:

- src/hyr_engine.c — initializes a bounded HYR world, advances its fixed-step clock, creates generation-qualified fighter proxy entities, synchronizes a Potreby match snapshot, exposes candidate-pair diagnostics/state hash and calls the software renderer.
- src/hyr_ai.c — adapts HopeYouRise/Reaper combat decisions to Potreby's ordinary input bitmask.
- src/combat.c — Potreby's authoritative combat and match state.
- src/replay.c — deterministic input/step/round replay records.
- src/round_director.c and simulation/round_director.rpr — round sequencing and policy.
- docs/HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md — pinned engine source, clock/frame ownership, atlas/animation use and runtime boundaries.
- docs/HOPE_YOU_RISE_INTEGRATION_RU.md — AI/combat-policy adapter summary.

The integration note pins upstream source revision dbb58c87842de138f8ffad817e0806491649899b from Ivan-VHS/Reaper, vendored at projects/potreby/vendor/hope_you_rise/. Keep this provenance when refreshing the vendor snapshot.

### Authoritative frame flow

1. The host collects input and asks the HYR clock for a bounded number of due ticks.
2. For each due tick, human and optional CPU input enter Potreby's normal input queue.
3. Potreby runs potreby_match_step() and commits its own combat state.
4. The host synchronizes the resulting fighter snapshot into HYR.
5. HYR provides broad-phase/debug and state-hash information; these are diagnostic, not damage decisions.
6. The presentation path consumes the synchronized view and a host-owned surface. The host owns window creation and present.

The same tick must not be applied twice. If a buffer is too small, the presentation API must return without partially advancing its cursor, so the host can retry after resizing outside the hot loop.

### Combat authority

Potreby remains authoritative for startup/active/recovery, hitboxes, hurtboxes, pushboxes, contact confirmation, damage, stun, hitstop, rounds and replay. HYR AABB pairs are candidate/debug information only; they do not prove a hit and must never apply damage.

The AI adapter may use Aggressor, Duelist and Breaker profiles. Translation is intentionally conservative: Dodge is movement without invulnerability, Slide is disabled, Feint is a no-op, Block maps to Guard, and Ability maps to Potreby's existing Special move. Do not surface disabled/no-op options as completed game mechanics.

## 4. Current game and content work

The product canon defines Potreby as an original 2D/2.5D fighting game with a tactical, readable combat loop, clear intent/contact/response phases, resource management and deterministic resolution. The game's own fighter roster, arenas, action vocabulary, HUD and visual identity remain Potreby-owned.

The current DAK project status note records a 0.5.0 workstream and a 15-fighter selectable roster. Earlier DAK integration text listing eight archetypes documents an initial implementation slice, not the current intended roster. Use current data/fighters.v1.json, versioned manifests, project source and tests to establish exact fighter data at build time. Do not promote placeholder rows or generated workbook values to final balance data.

The visual pipeline is partly described and partly implemented: caller-owned animation clips, per-fighter playback state, Q16.16 timing/hitstop, draw offsets, support anchors, composite parts and a host-side render-packet builder are recorded in the project status. The packaged X11 loop, complete production atlases, GPU context/shaders/uploads, visual regression screenshots and frame-pacing qualification remain separate gates.

## 5. Consolidated source and planning inventory

| Source | Role | How it is used |
|---|---|---|
| 01-Product-Canon/POTREBY_CANON_v1.md | Product authority | Resolve design and naming conflicts |
| 02-Current-Source/v0.4.0/ and current DAK project source | Versioned source snapshots | Preserve provenance; verify actual implementation against current source |
| 03-DAK-Integration/ | Reaper/DAK integration contracts, schemas and combat source | Keep ABI and ownership explicit |
| 04-GDD-and-Roadmaps/Fighting_Game_Master_GDD_45x272.xlsx | Detailed game design workbook | Candidate mechanics and production checklist |
| 04-GDD-and-Roadmaps/Fighting_Game_Potreby_Enhanced.xlsx | Enhanced GDD and production planning | Candidate implementation details; verify values against code |
| 04-GDD-and-Roadmaps/Reaper_Game_Engine_Roadmap_0_to_100.xlsx | Engine roadmap | Task ordering from foundation through release |
| 04-GDD-and-Roadmaps/gdd-source-map.md | Workbook provenance map | Source-to-code traceability and placeholder warnings |
| Art/, assets/, atlases and manifests | Visual source and content provenance | Import only assets with verified origin and metadata |
| Complete Fighting Library archives | Historical art/source custody | Reference and migration only; not automatic runtime content |

The two GDD workbooks and the 0–100 engine roadmap already exist in the Potreby repository. This integration note points to them; it does not create duplicates or overwrite source workbooks.

## 6. Engine roadmap tailored to Potreby

| Priority | Workstream | Acceptance gate |
|---|---|---|
| P0 | Preserve one authoritative Potreby combat state and exact tick order | Same input stream yields identical per-step state digest |
| P0 | Keep HYR clock/projection adapter bounded and generation-safe | Tick, stale-handle, overflow and buffer-retry tests |
| P0 | Keep Reaper CPU policy inside Potreby's normal input path | Positive/negative policy tests and action revalidation |
| P1 | Complete fighter move/frame data and collision visualization | Per-move startup/active/recovery and hit/hurt/push fixtures |
| P1 | Complete sprite atlas metadata, pivots, frame clips and animation events | Asset manifest validation and deterministic clip tests |
| P1 | Connect host render-packet builder to the actual packaged render loop | Screenshot regression on supported host |
| P2 | Add asset import/streaming and scene-authoring workflow | Provenance, bounded decode, hot-reload and failure tests |
| P2 | Complete replay playback and differential match testing | Versioned replay round-trip and state-hash equality |
| P3 | Qualify controller/window/surface/session providers | Real provider conformance and explicit user/session authority |
| P3 | Consider online/rollback work only after replay and transport gates | Authenticated transport, bounded rollback and peer divergence tests |
| P3 | Qualify packaging, accessibility, performance and release | Reproducible packages, soak tests and declared platform evidence |

This roadmap does not mean every stage is implemented. Online PvP, a production GPU renderer, native launch/session broker, full save system and complete editor remain gated until source and test evidence exists.

## 7. Build and verification

The DAK project documents these focused CTest targets:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel --target \
  dak_game_engine_tests \
  dak_potreby_combat_tests \
  dak_potreby_round_director_tests \
  dak_potreby_hyr_ai_tests \
  dak_potreby_hyr_engine_tests
ctest --test-dir build --output-on-failure \
  -R 'dak-game-engine-core|dak-potreby-combat|dak-potreby-round-director|dak-potreby-hyr'
~~~

Run Reaper policy checks with the repository-pinned Reaper reference runtime/CI. Do not claim a complete game build or playable window based only on headless/native library tests. The packaged X11 render loop, GPU path, real input and final asset set each require their own smoke/acceptance evidence.

## 8. Content and dependency rules

1. Keep Potreby's fighter, arena, combat, match, profile and presentation semantics separate from HopeYouRise product content.
2. Keep HYR source pinned and record its upstream revision, license, patch set and local compatibility changes.
3. Preserve DAK and Reaper ABI/schema versions; reject stale generations, malformed inputs and excess buffers.
4. A broad-phase pair is not a hit; only Potreby's authoritative combat rules can confirm contact and apply damage.
5. Keep historical workbooks, archives and generated placeholders as provenance until validated against source.
6. Do not import third-party characters, logos, levels, animation, source or music without rights/provenance review.
7. Keep audio engines and production modules outside Potreby, DAK, Reaper and HYR. Existing audio archives remain source material only; this integration adds no audio runtime.

## 9. Related project links

- [Potreby canonical product specification](../01-Product-Canon/POTREBY_CANON_v1.md)
- [GDD and engine roadmap folder](.)
- [DAK HYR host integration](https://github.com/Ivan-VHS/DAK/blob/main/docs/HYR_USER_SPACE_INTEGRATION_V1.md)
- [DAK game engine core](https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_GAME_ENGINE_CORE_V1.md)
- [Reaper HYR engine source](https://github.com/Ivan-VHS/Reaper/tree/main/hyr)
- [Reaper HopeYouRise integration docs](https://github.com/Ivan-VHS/Reaper/tree/main/docs)
