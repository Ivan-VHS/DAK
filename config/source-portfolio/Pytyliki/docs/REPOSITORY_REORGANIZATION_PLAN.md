# План реорганизации дерева — Pytyliki

**Базовый профиль:** [REPOSITORY_STRUCTURE_PROFILE.md](REPOSITORY_STRUCTURE_PROFILE.md).  
**Основной контур:** C11 processor diagnostics, CMake/CTest, bounded measurements и отдельная desktop workbench surface.

## Сохраняемые канонические области

- `src/` и `include/` — native implementation и публичные C interfaces.
- `cmake/` — build modules и platform/build configuration.
- `tests/`, `fixtures/`, `schemas/`, `contracts/` — проверка, входные данные и versioned boundaries.
- `desktop/` — Workbench host UI; не смешивать его с native measurement core.
- `docs/`, `scripts/`, `tools/`, `.github/workflows/` — документация, воспроизводимые инструменты и CI.
- Существующие архитектурные каталоги и registries сохраняются как canonical sources, если профиль не объявляет обратное.

## Приоритетные действия

1. Сверить каждый CMake target с фактическими файлами в `src/` и публичными заголовками `include/`.
2. Сопоставить CTest discovery, fixtures и ABI/conformance workflows с путями в профиле.
3. Разделить native CLI/workbench backend и host desktop package в README, release workflow и тестах.
4. Установить происхождение и назначение крупных data/assets/vendor files; не удалять их только по размеру или возрасту.
5. Проверить, что structural validator не заменяет CMake build, CTest, ABI и processor-report tests.
6. Для будущих переносов обновлять CMake, tests, fixtures, schemas, workflows, packaging и все ссылки одним PR.

## Что не делать

Не переносить весь проект под один `src/`; не возвращать в default build неподдерживаемый legacy GUI path без ремонта интерфейсов; не выдавать simulated MMIO или host-side measurement за физическое управление оборудованием.

## Критерий завершения

Чистый clone собирает заявленные targets, CTest и контрактные проверки проходят, структура описана в профиле, а фактический статус каждого desktop/native surface подтверждается соответствующими тестами.