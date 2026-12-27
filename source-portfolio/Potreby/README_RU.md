# Potreby + VentuSample — пакет калибровки и release-hardening

Дата подготовки: 25 декабря 2026 г.

Это **пакет изменений поверх существующих репозиториев**, а не полный исходный checkout. Он содержит новые исходники, тесты, схемы, документацию и два установщика, которые применяют изменения к уже склонированным репозиториям.

## Состав

### Potreby

- `Potreby/apply_potreby_updates.py` — безопасно копирует новые файлы и обновляет существующие Reaper-модули, AI, CI, release workflow, Reaper contract workflow и валидатор данных.
- `Potreby/02-Current-Source/v0.4.0/reaper/source/potreby_combat_calibration.rpr` — 60 Hz combat timing, adaptive recovery tuning, hit-frame timeline, dynamic hurtbox/legacy hitbox hook, body-segment metadata, micro-cancel, transient hitstop, integer style/hype multiplier, launch/apex metadata, waveform profile metadata, deterministic procedural-pattern step and combo director.
- `Potreby/02-Current-Source/v0.4.0/reaper/source/potreby_replay_dump_v1.rpr` — bounded build/commit provenance envelope around existing replay-v1 data; host retains file IO.
- `Potreby/02-Current-Source/v0.4.0/reaper/tests/test_combat_calibration.rpr` — calibration acceptance tests.
- `Potreby/tools/create_release_manifest.py`, `Potreby/schemas/potreby.release.v1.schema.json`, `Potreby/tests/test_release_manifest.py` — source-bound release inventory, per-file SHA-256 and mutation detection.
- `Potreby/docs/` — integration map and release checklist addendum.

### VentuSample

- `VentuSample/apply_ventusample_updates.py` — installs the new source files, integrates the bus into the deterministic game-audio pack generator and registers CTest.
- `VentuSample/src/impact_signal_bus.{hpp,cpp}` — deterministic offline float-PCM impact synthesis for Light/Heavy/Special/Guard/WallSplat profiles, 32 Hz sub mass, transient/body, DC removal, linked stereo, deterministic seed and peak/headroom diagnostics.
- `VentuSample/tests/test_impact_signal_bus.cpp` — determinism, stereo coherence, profile differentiation, boundedness and strength tests.
- `VentuSample/docs/IMPACT_SIGNAL_BUS_V1.md` — signal contract and limitations.
- `VentuSample/*.patch` — reviewable standalone patch hunks for the integration points.

## Применение

Сначала склонируйте оба актуальных репозитория и проверьте, что рабочие деревья чистые.

Из корня распакованного пакета:

```bash
python Potreby/apply_potreby_updates.py /path/to/Potreby
python VentuSample/apply_ventusample_updates.py /path/to/VentuSample
```

Установщики намеренно отказываются перезаписывать уже существующий файл с отличающимся содержимым и требуют точного совпадения ключевых исходных блоков. При отказе сначала сверьте upstream diff, затем разрешите конфликт вручную; не используйте принудительное перезаписывание.

## Проверка Potreby

Из корня Potreby:

```bash
python -m py_compile tools/create_release_manifest.py tools/validate_data.py
python -m unittest discover -s tests -p 'test_release_manifest.py' -v
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build -C Release --output-on-failure
python tools/validate_data.py
```

Reaper acceptance checks выполняются workflow `reaper-contracts.yml` на закреплённой версии Reaper. CI расширен так, чтобы проверять движок, AI, calibration, replay dump и acceptance tests, а не только два старых сценария. Release workflow проверяет совпадение tag/version, ищет реальное имя CPack-архива, проверяет его содержимое, SHA-256 и provenance manifest.

## Проверка VentuSample

Из корня VentuSample:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Новая подсистема отдельно собирается обычным C++20 компилятором:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow \
  -Isrc src/impact_signal_bus.cpp tests/test_impact_signal_bus.cpp \
  -o impact_signal_bus_tests
./impact_signal_bus_tests
```

## Архитектурные границы

- Potreby сохраняет авторитетный целочисленный 60 Hz simulation clock и не содержит PCM, audio device или callback-код.
- DAK-host может преобразовать logical impact event в собственный зарегистрированный asset ID и enqueue через `dak_game_audio_emit`; ID не придумываются в Potreby.
- VentuSample отвечает за PCM/DSP/offline synthesis. `MaxPuritySignalBus` — offline генератор, не realtime callback.
- Body segments и launch/apex в этой версии являются детерминированными host-facing данными; они не объявляются готовой сегментной collision physics или воздушной физикой.
- True-peak значение impact bus — 4× windowed-sinc engineering estimate, а не сертификат ITU-R BS.1770.
- Остальные репозитории использованы как scoped contracts: Reaper runtime/compiler boundary, DAK fixed-point/event queue, SAM frame-budget evidence, Kaskad signal determinism, Kungen observable movement/recovery metrics, Pytyliki release/package guarantees и OPlague fail-closed evidence discipline. Их нерелевантный код не скопирован в Potreby.

## Статус проверки

В среде подготовки успешно прошли:

- 4 unit tests для release manifest;
- проверка manifest schema и пересчёт file hashes на тестовом пакете;
- C++20 compile + impact signal bus tests;
- отдельный synthetic application test каждого установщика на чистом фиктивном checkout.

В среде подготовки не запускались полный CMake build Potreby/VentuSample, X11 smoke test, настоящий Reaper parser/runtime acceptance и platform release builds. Их проверяют CI после применения пакета.

## Статус загрузки в GitHub

Созданы ветки `codex/combat-calibration-release-quality` в Potreby и `codex/impact-purity-signal-bus` в VentuSample. Однако GitHub API вернул `403 API rate limit exceeded` на операции создания файлов/коммитов. Поэтому в эти ветки **пока не записаны изменения и PR не создан**. Пакет ниже — проверенный локальный patch delivery, а не опубликованный GitHub commit.
