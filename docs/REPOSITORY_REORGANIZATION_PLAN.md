# План реорганизации дерева — DAK

**Базовый профиль:** [REPOSITORY_STRUCTURE_PROFILE.md](REPOSITORY_STRUCTURE_PROFILE.md).  
**Продуктовая область:** ОС Duck и её boot/kernel/native foundations, host desktop surfaces и ecosystem integration.

## Сохраняемые канонические области

- `boot/`, `duckboot/`, `kernel/` — загрузка и kernel/target code.
- `foundation/`, `native/`, `runtime/`, `include/` — native primitives и интерфейсы.
- `dakos/`, `apps/`, `desktop/`, `mora/`, `mobile-dak/` — system policies и host/user-facing surfaces.
- `tests/`, `schemas/`, `manifests/`, `catalogs/`, `.architecture/`, `policy/` — contracts, maturity registries и evidence.
- `tools/`, `scripts/`, `third_party/`, `docs/`, `.github/workflows/` — tooling, pinned upstream inputs, documentation и CI.

## Приоритетные действия

1. Сверить linker/build/boot image targets с физическими каталогами и pinned boot inputs.
2. Жёстко отделять kernel/target execution evidence от host desktop, browser/PWA, automation и mock-up.
3. Для каждой новой subsystem связывать requirement → contract → implementation → tests → evidence → status.
4. Проверить `CMakeLists.txt`, `CMakePresets.json`, package scripts, image builders, QEMU workflows и native test discovery.
5. Сохранять один источник правды для DABI64/system policies и не копировать версии контракта в соседние репозитории без compatibility mapping.
6. Не создавать пустые `drivers/`, `libc/`, `src/arch/` или новые корни, если реальная реализация остаётся в другом месте.

## Что не делать

Не называть host application kernel desktop; не объединять Reaper policy с native enforcement без реализации; не удалять pinned third-party inputs; не переписывать Git history ради внешнего вида дерева.

## Критерий завершения

Чистый clone собирает declared host/target checks; QEMU/boot evidence явно привязан к commit и стадии; profile не смешивает реализованные, частичные и планируемые subsystem.