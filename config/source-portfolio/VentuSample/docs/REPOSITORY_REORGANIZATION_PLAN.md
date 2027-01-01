# План реорганизации дерева — VentuSample

**Базовый профиль:** [REPOSITORY_STRUCTURE_PROFILE.md](REPOSITORY_STRUCTURE_PROFILE.md).  
**Основной контур:** offline deterministic audio generation, C++20 application core и C11 DSP/compatibility surfaces.

## Сохраняемые канонические области

- `src/` — native engine, processing, musical timebase и app integration.
- `src/compat/` — отдельно ограниченные compatibility adapters.
- `tests/`, `schemas/`, `examples/` — CTest/native regression, presets/packs contracts и reproducible inputs.
- `assets/`, `vocabulary/`, `data/` — творческие ресурсы, метаданные и словари с provenance.
- `cmake/`, `scripts/`, `docs/`, `.github/workflows/` — build, tooling, manuals и automation.

## Приоритетные действия

1. Для каждого CMake target определить owner и входящие зависимости: engine, DSP, desktop/Qt и compatibility.
2. Разделить runtime source, creative assets, generated audio, sample packs и preset metadata.
3. Проверить deterministic outputs: seed, version, sample rate, channel count, bit depth и manifest version.
4. Зафиксировать ограничения импортируемых аудиофайлов, parsing, memory и processing budgets.
5. При перемещении файлов обновлять CMake, CTest, preset/pack schemas, example paths, desktop package и release workflows.
6. Не вводить Python как новый runtime или helper layer; новые функции остаются в C++20/C11 стеке.

## Что не делать

Не переносить assets внутрь DSP engine; не считать каталог пресетов доказательством доступности UI функции; не выполнять destructive batch processing во время структурного аудита; не менять audio semantics в PR, который только перемещает файлы.

## Критерий завершения

Native build, CTest, deterministic fixtures и pack validation проходят в чистом клоне; пользовательская документация различает поддерживаемые engine functions и запланированные UI возможности.