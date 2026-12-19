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

This document records intended v0.5.0 checks. Build/test results are published only after a clean package extraction, Release build, CTest and `--self-test`. Reaper acceptance tests are authored but require the Reaper reference runtime; they are not claimed as executed.

## Integration boundaries

- Reaper core contract: deterministic 60 Hz logic.
- Native host: C++20/X11 tactical presentation and input; shared DAK animation C ABI, a C++20 host adapter and a backend-neutral sprite packet builder are present.
- The adapter can expand a composed animation pose into renderer draw records. The packet builder resolves atlas/page metadata, texture-array layers, UVs, sampler/alpha compatibility, stable sorting and batches, plus a resident fallback for streaming misses.
- The full atlas catalog is validated at load/refresh, not per frame. Frame buffers and scratch storage are caller-owned; no allocation or lock is performed by the packet-building hot path.
- The packaged X11 render loop still does not consume these packets. GPU context/shaders/uploads, host streamer/eviction, complete fighter atlases, rendered screenshot regressions and p50/p95/p99 GPU/frame-pacing qualification remain unverified. Rollback transport, production replay playback, zero-allocation simulation arenas, native DSL-to-bytecode compiler, online PvP and Duck shell atomic-update wiring also remain unqualified.

## Live sprite rendering and time-based timeline increment

- DAK now exposes a backend-neutral sprite packet builder alongside its shared C17 animation ABI. Atlas catalog validation, composite pose expansion, per-frame asset resolution, stable layer/depth ordering and caller-owned GPU instance/batch records are separate from the platform renderer.
- Atlas pages declare RGBA8 or INDEX8. Indexed pages are nearest-sampled before palette lookup; transparent colour pages use premultiplied alpha. Pixel-art nearest sampling, texel-centre linear UVs, mip-safe extruded frames and resident fallback behavior have explicit contracts and C test coverage.
- Immutable Reaper animation clips can be flattened into GPU-uploadable clip/frame/part/timeline-entry tables. Per-actor tracks use Q16.16 start time, playback rate, world-time scale and local-time offset; CPU resolver provides the deterministic reference for once/loop/ping-pong.
- This is presentation-only. Gameplay events, attack phases, collision, hit confirms and accepted root motion remain on the Reaper simulation timeline.
- The packaged X11 host render loop still does not consume the packet/timeline API. GPU shaders/context/uploads, real atlas streaming/eviction, visual screenshot regressions and measured frame/GPU performance remain unqualified. GitHub Actions results must be checked before calling the increment verified.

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
