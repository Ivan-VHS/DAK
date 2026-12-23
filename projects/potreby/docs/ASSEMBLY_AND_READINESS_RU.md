# Potreby — карта объединения наработок

## Канонический runtime

Активная сборка использует C17 combat core и HopeYouRise runtime. Qt 6 — оконный/input/presentation host. Функции симуляции не переносятся во второй движок и не зависят от UI или звука.

~~~text
Qt keyboard / window
        |
        v
Potreby combat input contract
        |
        v
C17 match state machine (60 Hz)
        |                    \
        v                     v
CPU Duelist                Replay API
        |
        v
HopeYouRise world sync / broadphase / state hash
        |
        v
Software presentation in Qt host
~~~

## Что сведено

- Одна версия roster, 15 playable fighter IDs и отдельная схема для 9 арен.
- Детерминированная боевая логика: sequence-checked inputs, frame buffer, move phases, hit confirmation, guard, stun, hitstop, timer and round scoring.
- CPU использует тот же input interface, что и человек.
- HYR синхронизирует отображаемый мир с авторитетным match state.
- Qt host проводит выбор бойцов, local CPU/2P duel, паузу, rematch и first-to-two progression.
- Портретный атлас встроен в Qt resource, но используется только для roster UI.

## Материалы, которые не следует ошибочно считать активным кодом

- reaper/ contracts — декларации/правила и acceptance files, а не активная runtime-вилка в Qt host.
- src/replay.c — записываемый codec/playback API; нет отдельного Replay Lab экрана.
- src/round_director.c — библиотечный модуль/тесты; не заменяет основную боевую симуляцию.
- Каталог 9 арен — данные; визуальный host пока не переключает девять законченных сцен.
- 15-клеточные арт-листы roster 01–15 и 16–30 — concept/reference art, не готовые покадровые animation clips.
- WAV/MP3 архив — пользовательские исходники и reference. Наличие файла не означает clearance, права использования или привязку к cue.

## Source archive custody

- Library path: /Potreby/Consolidated Production Library/Potreby_Complete_Fighting_Library_v1.zip
- Size: 142,911,318 bytes
- SHA-256: 29212037be7451e9787eb6397373bb3951bdb7baeb2734f585e5b623567121b2
- Manifest: 53 indexed files; repository copy at projects/potreby/assets/production-library-manifest.v1.json.
- Art: two original 15-cell sheets, two processed 15-cell atlases, legacy images, portrait/contact-sheet references and three retained legacy ZIP packs.
- Audio: nine WAV and nine MP3 files with checksums and technical metadata.
- Code/policy: preserved Reaper and C++ 0.3 snapshots plus the consolidated project canon.

Архив остаётся в пользовательской библиотеке; Git получает манифест custodian, ссылочную карту и ресурсы, которые действительно подключены в активной сборке. Исторические ZIP-паки не распаковываются поверх current source и не перезаписывают активные данные.

## Next production gates

1. Подготовить/утвердить body sprite sheets и idle/walk/attack/hit/block/KO animation clips для каждого из 15 бойцов.
2. Завершить девять арен: geometry, art layers, stage bounds, hazard telemetry and counterplay.
3. Создать host screens для Arcade, Training, Fighter Archive и Replay.
4. Включить аудио только после source mapping, лицензий, loudness and cue tests.
5. Добавить persistence and match settings.
6. Квалифицировать GPU path и детерминированность между платформами до network/rollback.
