# Potreby status — 0.5.0

- Ростер открыт: 15 playable fighters; 14 портретов из Library `/Potreby/Character Art` + Щербатый/GAPJACK из уже существующей ветки проекта.
- Все 14 library fighter IDs 1–14 сохранены без перестановки; Shcherbaty — ID 15 и получает процедурную графику, не подменяющую чужой портрет.
- Select/Gallery: раскладка 5×3; вертикальный шаг выбора равен пяти; title/training/HUD тексты обновлены.
- Reaper fighter data и Arcade opponent rotation используют 15 именованных бойцов.
- Щербатый: Row Ledger, Pickpocket Guard (12 reflect, range 270), Lost Fruit guard-break, +12% damage, Reaper meter theft до 8.
- Native combat regression tests расширены для signature, guard break, close reflect и Row Ledger.
- Native RNG переведён на PCG32; начальный seed включается в match trace.
- The legacy native X11 source preserves nine arena definitions and a 30-entry legacy fighter table; Final Ray is a separate thirteen-arena browser-preview increment.

## Verification

This document records intended v0.5.0 checks. Build/test results are published only after a clean package extraction, Release build, CTest and `--self-test`. Reaper acceptance tests are authored but require the Reaper reference runtime; they are not claimed as executed.

## Integration boundaries

- Reaper core contract: deterministic 60 Hz logic.
- Native host: C++20/X11 tactical presentation and input; shared DAK animation C ABI, a C++20 host adapter and a backend-neutral sprite packet builder are present.
- The adapter can expand a composed animation pose into renderer draw records. The packet builder resolves atlas/page metadata, texture-array layers, UVs, sampler/alpha compatibility, stable sorting and batches, plus a resident fallback for streaming misses.
- The full atlas catalog is validated at load/refresh, not per frame. Frame buffers and scratch storage are caller-owned; no allocation or lock is performed by the packet-building hot path.
- The packaged X11 render loop still does not consume these packets. GPU context/shaders/uploads, host streamer/eviction, complete fighter atlases, rendered screenshot regressions and p50/p95/p99 GPU/frame-pacing qualification remain unverified. Rollback transport, production replay playback, zero-allocation simulation arenas, native DSL-to-bytecode compiler, online PvP and Duck shell atomic-update wiring also remain unqualified.

## Shared animation runtime increment

- DAK owns a C17 clip player inside the shared dak_game_engine library; clips and frame arrays remain immutable host-owned data with no fixed engine clip table.
- Supported presentation data: once/loop/ping-pong playback, Q16.16 time scale and hitstop, move-phase tags, support anchors, draw offsets, root-motion deltas, independent palettes, composite image parts and silhouette flags.
- The host receives bounded prefetch asset-ID hints; actual asynchronous package I/O, cache eviction, decode and GPU uploads remain host responsibilities.
- Potreby has a C++20 bridge and standalone CI link-test. This proves the ABI boundary, not a completed render-loop or artwork integration.

## Source maintenance

- The release bundle remains the verified v0.5.0 baseline.
- The Potreby CI job expands the checksum-verified bundle to `unpacked-source-v0.5.0/` after the package build, test and self-test gates.
- Subsequent implementation work should modify the editable source tree and roll changes into a new versioned package only after repeatable build evidence exists.

## Animation-to-render frame bridge increment

- C++20 host adapter now exposes `advanceAndPrepareRenderFrame` and `prepareRenderFrame` to compose authoritative tick input, animation pose, atlas lookup and GPU-ready packet buffers.
- A buffer-capacity shortfall returns the current pose/player state. The host may grow buffers outside the frame loop and retry packet preparation without advancing combat ticks twice.
- Hitstop is represented by a zero visual time scale; the authoritative Reaper combat simulation and hitbox timing remain separate.
- Premultiplied translucent sprites sort far-to-near per authored layer and keep stable source order at equal depth. Texture-set changes cannot reorder transparent sprites.
- Tests cover the composition path, buffer retry, resolved frame asset, hitstop and equal-depth transparent texture-set conflicts.
- The packaged X11 renderer, GPU resource backend, additional hit-reaction/KO/intro/victory clips, visual regression and GPU performance qualification remain separate gates. CI is required before this increment is marked verified.


## Roster boundary

Only the 15 canonical fighters are selectable. All forty archived source technique systems are inherited by each fighter with individual mastery. Archived source profiles do not become extra slots and are not paired. Fifteen full-body SVG atlases now exist with idle/punch/kick/guard clips; native render-loop playback and screenshot regression remain pending.


## Final Ray zone — current increment

- `data/arenas.v1.json` contains thirteen Final Ray arenas, two combatants, one shared fighting plane, frozen backgrounds and no interactive hazards.
- `apps/potreby/preview/playable-arena.html` loads all thirteen IDs and draws a distinct composition and palette per stage. It remains a separate JavaScript 1×1 prototype, not native simulation parity.
- The legacy X11 source still contains nine hard-coded arenas and a 30-entry legacy fighter table. Native renderer integration, stage-catalog bridge, atlas playback and screenshot regression remain release gates.
- Library provenance and inclusion decisions are recorded in `docs/library-ingestion.md`. No audio runtime or audio assets are imported into Potreby.
