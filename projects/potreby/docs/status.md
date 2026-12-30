# Potreby — статус интеграции

**Срез:** 24 декабря 2026 года.  
**Канонический target:** C17 combat core + Qt 6 native host + HopeYouRise presentation runtime.  
**Сетевая модель:** offline 1×1.

## Реализовано в исходниках

This document records the v0.5.0 baseline and the current production-contract increment. The Reaper reference runtime is vendored under `projects/reaper`; its combat and composite-policy checks are run by `potreby-check.yml`. A capability is treated as verified only after the corresponding workflow reports success.

## Combat policy increment

- Combat ABI minor advanced to 1.2 to reflect the eight-entry input ring.
- The input ring keeps at most eight pending attack edges; entries expire after eight authoritative simulation frames.
- Zero-frame Recovery is valid and transitions directly from Active to Idle.
- Reaper policy validates the complete 15-fighter roster and the same eight-slot/eight-frame input contract.
- The `.neka` input-admission composite is built from explicit `.ne` stages and a `.ka` link; its Reaper test rejects malformed counts without mutating the native combat state.
- Native combat CTest includes 20 seeded replay round trips and 1,000 headless scripted-bot rounds rotating through the 15-fighter roster.

## Интеграционный increment

- Восстановлены 15 WAV-ресурсов и source voice-bank manifest, на которые ссылались host и package script.
- Добавлен Qt resource collection с alias, совпадающими с `qrc:/potreby/audio/<fighter>.wav`.
- Исправлено управление P1: раньше host обрабатывал только Space, хотя UI показывал A/D + F/G/H + S. Теперь P1 использует общий input-mask path; Space остаётся alias лёгкой атаки.
- Project manifest и документация выровнены под реальные C17/Qt/HYR исходники; ограниченная Reaper policy не выдаётся за runtime.
- Статичные концепты отделены от production animation assets.

## Проверка

Этот increment отправляется отдельной веткой. Успешная сборка и тесты считаются подтверждёнными только после завершения GitHub Actions для commit/PR; локальное изменение исходников само по себе не является доказательством.

## Не завершено

- C++20 host adapter now exposes `advanceAndPrepareRenderFrame` and `prepareRenderFrame` to compose authoritative tick input, animation pose, atlas lookup and GPU-ready packet buffers.
- A buffer-capacity shortfall returns the current pose/player state. The host may grow buffers outside the frame loop and retry packet preparation without advancing combat ticks twice.
- Hitstop is represented by a zero visual time scale; the authoritative Reaper combat simulation and hitbox timing remain separate.
- Premultiplied translucent sprites sort far-to-near per authored layer and keep stable source order at equal depth. Texture-set changes cannot reorder transparent sprites.
- Tests cover the composition path, buffer retry, resolved frame asset, hitstop and equal-depth transparent texture-set conflicts.
- The packaged X11 renderer, GPU resource backend, full fighter art sheets, visual regression and GPU performance qualification remain separate gates. CI is required before this increment is marked verified.

## Tactical Cell Combat v2 — source increment

- Added an eight-cell C17 tactical director and matching Reaper policy companion.
- The director builds a deterministic 5–15 second schedule per cell, emits fifteen integer-timed beats per cell, resolves circular neighbour patterns and submits ordinary input masks through the existing Potreby input API.
- Added deterministic jump input/vertical physics. Jump height is included in world hitbox/hurtbox geometry, render transform, snapshots, interpolation and state digest.
- Extended replay input validation for the Jump bit and mapped W / Up to Jump in the desktop host.
- Added C17 tactical-cell and jump/replay regression test sources.
- Added Qt desktop menu entries for Tactical vs CPU and Tactical Local Versus, a keyboard/mouse eight-cell plan editor, seeded CPU plan generation, per-round tactical director integration, replay input capture and a live cell/beat HUD.
- **Verification status:** code and tests are committed on a feature branch; the full DAK build, CTest, Reaper runtime tests and packaged renderer smoke tests have not yet been confirmed. Do not mark them passed before CI/runtime evidence exists.
- Full design contract: docs/TACTICAL_CELL_COMBAT_V2_RU.md.
