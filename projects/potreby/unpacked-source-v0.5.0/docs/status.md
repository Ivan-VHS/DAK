# Potreby status — native host 0.7.0

## Реализовано в нативном host

- C++20/X11 host собирается отдельным CMake-проектом; версия CMake, CLI и window title синхронизированы на 0.7.0.
- Ростер содержит 30 стабильных fighter ID; в игровых данных описаны девять арен.
- Tactical setup: восемь ячеек, в каждой Attack / Maneuver / Mobile Guard; запуск боя разрешён после заполнения плана.
- Native combat movement в frame-loop: approach, retreat, footwork, смена линии и контроль дистанции.
- Range-aware strikes с промахом вне радиуса, mobile guard, maneuver/evasion, окна контратаки и close-range feint.
- Meter, фирменные приёмы, контекстная адаптация CPU, action poses, hitstop, slow motion, particles, flash, shake и wall-splat.
- Портретный атлас и индекс портретов входят в исходный репозиторий. При отсутствии full-body atlas host сохраняет процедурный fallback.
- --self-test, --help, --version и --asset-audit доступны без запуска игрового окна.

## Build, package and CI

- Нативная сборка выполняется из unpacked-source-v0.5.0, использует C++20, X11 и libpng.
- Бинарники размещаются в build directory, а не в source tree.
- Install tree использует GNUInstallDirs; asset resolver проверяет POTREBY_ASSET_DIR, install-relative ../share/potreby/fighters и development fallback.
- .github/workflows/potreby.yml собирает GCC и Clang, гоняет CTest, устанавливает приложение в изолированный prefix, проверяет --asset-audit, CLI и видимое окно под Xvfb.
- .github/workflows/potreby-check.yml проверяет ростер/версии/ресурсы и гоняет C17 combat, replay, round-director и package targets под ASan/UBSan.
- Успешность этих workflows подтверждается только результатами конкретного commit; факт наличия workflow сам по себе не означает PASS.

## Важная граница между боевыми runtime

- Native C++20/X11 host реализует текущий восьмиячеечный tactical match loop.
- Reaper/C17 содержит отдельную детерминированную 60 Hz симуляцию и собственный CPU/runtime; текущая C17 roster schema подтверждает только два fighter profiles: Ivan и Mora.
- Versioned adapter, который назначает Reaper единственным authoritative simulation и подключает host input/render к его state, ещё не подключён. Два execution path нельзя объявлять одним production runtime.
- C17 replay имеет версионированный little-endian codec, CRC32 и проверку state digest; но native host не пишет и не проигрывает этот формат как authoritative match replay.

## Непоставленные ресурсы и функциональность

- В репозитории есть 14 библиотечных портретов. Два ожидаемых full-body sprite atlas, full-body sprite index и 30 полноразмерных кадровых наборов отсутствуют. В metadata это теперь отмечено как missing_from_repository; shipped full-body count равен нулю, применяется procedural fallback.
- Полноценная система GPU/device rendering, asynchronous asset streaming и screenshot visual regression не квалифицированы.
- Audio runtime и игровые audio binaries не подключены.
- Подтверждён только Linux/X11 host. Windows, macOS и Wayland не квалифицированы; DAK shell registrar и package update/rollback не подтверждены.
- Controller hotplug, configurable bindings, resolution/focus lifecycle и accessibility regression не прошли платформенную сертификацию.
- Online PvP и rollback netcode не реализованы и не заявляются.
- Баланс frame data требует review и плейтестов; целевой seeded soak и измерения p50/p95/p99 ещё не приложены.

## Release decision

**NOT PRODUCTION READY.** Текущий increment закрывает проблемы сборки, установки, asset lookup и тестовых контрактов. Для production tag обязательны: зелёные CI на commit релиза, единая authoritative Reaper ↔ host интеграция либо документированное решение отказаться от неё, финальные утверждённые sprite/animation assets, тесты save/update/recovery, поддерживаемые platform/input/audio матрицы и измеренная игровая QA. Local-versus build не должен рекламироваться как online-capable.
