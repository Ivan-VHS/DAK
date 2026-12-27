# План реорганизации дерева — OPlague

**Базовый профиль:** [REPOSITORY_STRUCTURE_PROFILE.md](REPOSITORY_STRUCTURE_PROFILE.md).  
**Основной контур:** read-only hardware inventory, driver/package inspection и Rust interoperability.

## Сохраняемые канонические области

- `oplague/` — Python workbench/domain implementation.
- `crates/` — Rust interoperability crates.
- `tools/` — bounded reporting and inspection tools.
- `tests/`, `schemas/`, `examples/` — regression/integration checks, machine contracts и fixtures.
- `docs/`, `security/`, `federation/`, `assets/`, `.github/workflows/` — safety, integration provenance, media и automation.

## Приоритетные действия

1. Зафиксировать владение между Python application, Rust crates, schemas и UI adapters.
2. Проверить limits для импортируемых INF/ZIP/UDRV файлов: размеры, entry counts, path traversal, parsing depth и memory bounds.
3. Сверить schema validators и test fixtures с фактическими versioned package/device contracts.
4. Разделять device inventory, signature metadata, hash identity и manual-review candidate relations.
5. При изменении путей синхронно обновлять package imports, Cargo manifests, PyPI metadata, workflow filters, reports и docs links.
6. Проверить, что сборка и тесты не устанавливают драйверы, не запускают payloads и не модифицируют устройства.

## Что не делать

Не смешивать read-only inspection с driver install/flash operations; не считать подпись доказательством безопасности и hash доказательством publisher identity; не вводить formal proof или отдельный runtime без реальной необходимости.

## Критерий завершения

Clean clone воспроизводит native/host checks, тесты проверяют bounded parsing и safety boundary, а README не расширяет возможности за пределы проверенного поведения.