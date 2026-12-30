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

- Полные индивидуальные sprite atlases, animation frame sets и authored move presentation для 15 бойцов.
- Вывод animation clip poses в финальный Qt render loop и production GPU backend.
- Девять полноценных сцен с art, transitions и playable stage hazards; текущий JSON — каталог данных.
- Полноценные меню Training/Replay/Story, matchup tuning и соревновательный balance review.
- Проверенный Mora registrar/launcher и package lifecycle.
- Gamepad hotplug, focus recovery, accessibility и cross-platform release qualification.
- Online PvP и rollback.

Ни один из этих пунктов не следует считать готовым до появления реализации и проверок.
