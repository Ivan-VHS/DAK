# Potreby status — 0.5.0

- Ростер открыт: 15 playable fighters; 14 портретов из Library `/Potreby/Character Art` + Щербатый/GAPJACK из уже существующей ветки проекта.
- Все 14 library fighter IDs 1–14 сохранены без перестановки; Shcherbaty — ID 15 и получает процедурную графику, не подменяющую чужой портрет.
- Select/Gallery: раскладка 5×3; вертикальный шаг выбора равен пяти; title/training/HUD тексты обновлены.
- Reaper fighter data и Arcade opponent rotation используют 15 именованных бойцов.
- Щербатый: Row Ledger, Pickpocket Guard (12 reflect, range 270), Lost Fruit guard-break, +12% damage, Reaper meter theft до 8.
- Native combat regression tests расширены для signature, guard break, close reflect и Row Ledger.
- Native RNG переведён на PCG32; начальный seed включается в match trace.
- Сохранены девять арен, Иванов rhythm/last stand и Морин phase shift/guard reflection.

## Verification

This document records the v0.5.0 baseline and the current production-contract increment. The Reaper reference runtime is vendored under `projects/reaper`; its combat and composite-policy checks are run by `potreby-check.yml`. A capability is treated as verified only after the corresponding workflow reports success.

## Combat policy increment

- Combat ABI minor advanced to 1.2 to reflect the eight-entry input ring.
- The input ring keeps at most eight pending attack edges; entries expire after eight authoritative simulation frames.
- Zero-frame Recovery is valid and transitions directly from Active to Idle.
- Reaper policy validates the complete 15-fighter roster and the same eight-slot/eight-frame input contract.
- The `.neka` input-admission composite is built from explicit `.ne` stages and a `.ka` link; its Reaper test rejects malformed counts without mutating the native combat state.
- Native combat CTest includes 20 seeded replay round trips and 1,000 headless scripted-bot rounds rotating through the 15-fighter roster.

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
- The packaged X11 renderer, GPU resource backend, full fighter art sheets, visual regression and GPU performance qualification remain separate gates. CI is required before this increment is marked verified.
