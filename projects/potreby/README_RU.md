# Potreby — единый нативный файтинг Duck

Potreby — самостоятельный 2D-файтинг в составе Duck. В этом репозитории исходники, игровые данные, HUD, правила ввода, тесты и упаковка собраны вокруг одного авторитетного игрового цикла: 60 Hz combat simulation → HYR world sync → software presentation.

## Рабочая основа

- **15 бойцов** из единого канонического ростера: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leya, Marta, Nika, Boris, Max и Shcherbaty.
- **9 описанных арен** в data/arenas.v1.json. Каталог и правила существуют в данных; выбор и отдельная отрисовка всех девяти арен в текущем Qt-хосте ещё не подключены.
- **60 Hz deterministic combat** на C17: движение, состояния startup/active/recovery, hit/hurt boxes, урон, guard, stun, hitstop, таймер, раунды и best-of-three.
- **HopeYouRise (HYR)**: фиксированный такт, entity world, AABB broadphase, state hash и software renderer.
- **CPU Duelist** и локальный режим для двух игроков.
- **Выбор бойцов** с 14 портретами из индексированного атласа; для Shcherbaty используется текстовый fallback, поскольку его отдельный портрет в текущем атласе отсутствует.
- Библиотеки **replay codec/playback**, **round director** и отдельные **Reaper contracts** сохранены в одном проекте. Тесты ядра существуют; replay и round director пока не выведены в интерактивные экраны Qt-хоста.

Это реальная нативная вертикальная сборка для офлайн-дуэли, а не обещание готовых режимов, которых ещё нет в приложении.

## Сборка и запуск

Для ядра и упаковщика:

~~~sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=OFF
cmake --build build/potreby --parallel --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package
ctest --test-dir build/potreby --output-on-failure -R 'dak-potreby|dak-game-engine-core'
~~~

Для запускаемого Qt-приложения установи Qt 6 Widgets development package (на Ubuntu — qt6-base-dev qt6-qpa-plugins) и собери:

~~~sh
cmake -S . -B build/potreby-native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby-native --parallel --target potreby_native potreby-package
ctest --test-dir build/potreby-native --output-on-failure -R 'potreby-native-smoke|dak-potreby'
~~~

Qt host не требует Qt Multimedia: отсутствующая аудиобиблиотека не маскируется пустыми WAV-заглушками. В пакете есть явный отключённый voice-bank manifest, который включается после добавления проверенных исходников и прав. При POTREBY_BUILD_NATIVE=ON цель potreby-package включает сам исполняемый файл в bin/ и сохраняет каталоги project/assets/data внутри metadata/ архива Potreby-v1.pak.

## Управление

**Экран выбора:** A/D или ←/→ — выбрать бойца; Tab — переключить активного игрока; Enter — подтвердить выбор; C — CPU / Local 2P; Esc — сбросить выбор.

**Бой, игрок 1:** A/D — движение; F — лёгкий удар; G — тяжёлый; H — специальный; S — блок; Space — дополнительная клавиша лёгкого удара.

**Бой, игрок 2:** ←/→ — движение; J/K/L — лёгкий/тяжёлый/специальный удар; ↓ — блок.

**Матч:** C — переключить CPU и локального соперника; P — пауза; R — перезапуск; Enter — следующий раунд или rematch после завершения серии.

## Единый источник истины

- project.json — состав и границы продукта.
- data/fighters.v1.json — 15 игровых определений бойцов и их приёмов.
- data/arenas.v1.json — девять записей арен.
- src/combat.c, include/potreby/combat.h — авторитетные правила матча.
- src/hyr_ai.c — решения CPU.
- src/hyr_engine.c и vendor/hope_you_rise/ — такт, world sync и рендер.
- src/replay.c — детерминированная запись и воспроизведение ввода.
- src/round_director.c — безопасный выбор действий раунда.
- reaper/ и policy/ — Reaper-спецификации и контракты; они не объявляются отдельным исполняемым боевым движком Qt-приложения.
- assets/fighters/ — портретный атлас и индекс, встроенные в Qt resource.

## Что ещё не следует объявлять готовым

Полноценные покадровые спрайт-листы и боевые анимации всех бойцов, отдельные визуально завершённые сцены девяти арен, выбор режимов Arcade/Story/Training, интеграция replay и round director в UI, сохранения/прогрессия, завершённая звуковая дорожка, GPU backend, rollback/network PvP и сертифицированные межплатформенные билды — отдельные этапы. Их спецификации и исходные материалы сохраняются, но не выдаются за уже работающие пользовательские функции.

## Происхождение арт- и аудиоматериалов

Портретный атлас подключён только как меню/HUD-графика. Более крупные листы персонажей и исторические арт-паки индексируются отдельно и остаются reference/review, пока каждый персонаж, кадр и лицензия не прошли проверку. Девять WAV и девять MP3 из консолидированной библиотеки не объявляются игровыми ресурсами только потому, что находятся в архиве; voice bank по умолчанию выключен.

Полный архив исходных материалов: /Potreby/Consolidated Production Library/Potreby_Complete_Fighting_Library_v1.zip. SHA-256: 29212037be7451e9787eb6397373bb3951bdb7baeb2734f585e5b623567121b2. Полный индекс 53 файлов с их размерами и SHA-256 добавлен в projects/potreby/assets/production-library-manifest.v1.json. Сам архив сохранён в библиотеке пользователя; в Git добавлены индекс и только отобранные ресурсы активной сборки.
