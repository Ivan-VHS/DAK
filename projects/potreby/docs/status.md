# Potreby — фактическая готовность 0.5.x

## Единая игровая линия

Potreby использует один авторитетный цикл: ввод Qt host → проверка и подача команд в C17 combat core → fixed-step simulation на 60 Hz → синхронизация HYR world → software presentation. Reaper-файлы остаются спецификациями и проверяемыми контрактами, а не второй исполняемой боевой реализацией.

## Подключено в текущей ветке

- Канонический roster: 15 бойцов; 9 арен определены в игровых данных.
- Боевой resolver: движение, startup/active/recovery, hit/hurt boxes, hit, block, chip damage, stun, hitstop, таймер и серия first-to-two rounds.
- HYR runtime: accumulator, generation-checked entities, AABB broadphase, deterministic world hash и software renderer.
- CPU Duelist и локальные два игрока через keyboard host.
- Экран выбора ростера с индексированными 64×64 портретами для 14 бойцов и текстовым fallback для Shcherbaty.
- Qt host обрабатывает полный набор действий игрока 1 и игрока 2; Space — дополнительная клавиша лёгкого удара.
- Завершение раунда ведёт к следующему раунду через API ядра; после двух побед доступен rematch.
- Replay codec/playback, round director и их C тесты находятся в том же пакете, но пользовательский UI для них ещё не подключён.
- Пакет содержит manifest отключённого voice bank; отсутствующий звук не подменяется фиктивными файлами.

## Проверяемые команды

Core + package:

~~~sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=OFF
cmake --build build/potreby --parallel --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package
ctest --test-dir build/potreby --output-on-failure -R 'dak-potreby|dak-game-engine-core'
~~~

Native Qt host:

~~~sh
cmake -S . -B build/potreby-native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby-native --parallel --target potreby_native
ctest --test-dir build/potreby-native --output-on-failure -R 'potreby-native-smoke'
~~~

Наличие тестовой цели не означает, что конкретный commit уже прошёл её. Статус исполнения следует брать из Actions для этого commit.

## Открытые производственные этапы

1. Боевые sprite sheets и полные animation clips для всех 15 бойцов; текущий portrait atlas не является анимацией.
2. Реальные визуальные сцены девяти арен и выбор арены в host.
3. Arcade/Story/Training/Fighter Archive/Replay UI; replay и round director пока только библиотечные API.
4. Проверенные оригинальные WAV/OST, voice cue mapping и включение audio runtime после подтверждения происхождения и прав.
5. Сохранения, прогрессия и полноценные опции матча.
6. Нативный GPU backend и визуальная/performance qualification.
7. Network PvP, rollback, ranked и tournament flow — только после deterministic cross-platform, packet-loss, jitter и resync тестов.

## Работа с архивом библиотеки

Консолидированный архив /Potreby/Consolidated Production Library/Potreby_Complete_Fighting_Library_v1.zip содержит 53 индексированных оригинальных файла; полный индекс с размерами и SHA-256 каждого файла находится в assets/production-library-manifest.v1.json; архивный SHA-256: 29212037be7451e9787eb6397373bb3951bdb7baeb2734f585e5b623567121b2. Два 15-клеточных атласа и девять WAV/девять MP3 сохранены в архиве как источник. Новые 15 концептов 16–30 не добавляются в играбельный roster автоматически. MP3 остаются reference-only до аудита прав; WAV требуют cue mapping и подтверждения происхождения.

## Release rule

Release-ready означает чистую сборку, CTest, potreby_native --self-test, проверку целостности пакета и отдельный визуальный QA. Данный документ перечисляет подключённые модули и известные границы; CI результаты публикуются только по фактическим run IDs.
