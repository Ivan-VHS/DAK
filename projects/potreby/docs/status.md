# Potreby — статус интеграции

**Срез:** 24 декабря 2026 года.  
**Канонический target:** C17 combat core + Qt 6 native host + HopeYouRise presentation runtime.  
**Сетевая модель:** offline 1×1.

## Реализовано в исходниках

- 15 именованных fighter definitions и move slots.
- Детерминированная 60 Hz симуляция: startup/active/recovery, hit/hurt geometry, block, hit/blockstun, hitstop, pushback, combo window, таймер и раунды.
- Seeded RNG и state digest.
- Bounded input queue и CPU decision adapter.
- Replay API с версионированной сериализацией, CRC32 и digest checks.
- Procedural round director для AI-вводов с повторной валидацией.
- HYR C17 fixed-step clock, fighter projection, AABB candidate diagnostics, canonical world hash и ARGB8888 software renderer.
- Qt 6 host с экраном выбора 15 бойцов, CPU/local 2P, health HUD, pause/restart.
- 15 индивидуальных PCM16 mono 48 kHz voice clips; source bank и Qt resource manifest включены.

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
