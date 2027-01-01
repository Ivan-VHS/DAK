# DAK — Sovereign Roadmap 2027.1

**Срез единого портфельного плана.** Самостоятельной дорожной картой этот файл не является.  
**Канонический источник:** [Ivan-VHS/Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
**Машинный реестр:** [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
**Локальная привязка:** sovereign-roadmap.binding.v1.json  
**Версия:** 2027.1 · **Репозиторий:** Ivan-VHS/DAK

## Назначение и границы

**Роль:** Experimental x86_64 operating system and Mora integration tree.  
**Фокус:** Limine boot path, C11 kernel, DABI64, kernel memory/process/syscall/capability services and Mora desktop.

- DAK is the only authority for privileged machine state.
- A host build is not proof of a bootable or complete OS; QEMU and hardware evidence are separate.
- Reaper policy files do not replace native kernel enforcement or drivers.
- Installation, flashing, partitioning, secure-boot and privileged deployment require approval and rollback.

## Порядок портфеля

- **S0:** единая инвентаризация, владение, binding и консолидация документов.
- **S1:** семантика и toolchain Reaper.
- **S2:** типизированные межрепозиторные контракты и безопасная автоматизация.
- **S3:** нативная система, hardware и evidence.
- **S4:** исследовательские и производственные workbenches.
- **S5:** игровой движок и игра-клиент.
- **S6:** релизы, совместимость и независимая проверка.

Локальный список ниже показывает только задачи-владельцы этого репозитория. Зависимости и статусы синхронизируются с каноническим JSON. Нельзя переупорядочивать задачи локально или считать зависимость выполненной без receipt.

## Задачи репозитория

### DAK-001 — Qualify experimental x86_64 Limine boot and early kernel state
**Фаза:** S3 · **Статус:** planned  
**Зависимости:** нет  
**Приёмка:** host tests plus QEMU boot, memory-map and serial/framebuffer evidence

### DAK-002 — Close memory, process, scheduler and syscall/DABI64 paths
**Фаза:** S3 · **Статус:** planned  
**Зависимости:** DAK-001  
**Приёмка:** ring-3, page-table, context-switch, syscall ABI and failure rollback tests

### DAK-003 — Harden capability broker, VFS and service IPC boundaries
**Фаза:** S3 · **Статус:** planned  
**Зависимости:** DAK-002  
**Приёмка:** generation/revocation, path, permission, IPC bounds and recovery tests

### DAK-004 — Implement driver lifecycle with bounded DMA/IRQ/MMIO ownership
**Фаза:** S3 · **Статус:** planned  
**Зависимости:** DAK-003, OPL-003  
**Приёмка:** timeout/deadline, quiescence, revoke/unload and target-specific tests

### DAK-005 — Integrate user services, Mora, launcher and game-session contracts
**Фаза:** S5 · **Статус:** planned  
**Зависимости:** DAK-003, HYR-001, POT-003  
**Приёмка:** real service launch and UI integration; manifest/catalogue alone is not enough

## Критерий завершения

Статус **verified** допустим только при наличии результата реализации на точном commit, свежих успешных обязательных checks и artifact/test evidence с SHA-256. Отсутствующие или устаревшие данные не являются PASS.

## Исполнение

Reaper формирует порядок и проверяет условия. Реализация производится в этом репозитории его нативными инструментами и языками. До прохождения S2 удалённое автономное изменение репозитория запрещено; локальные изменения — только на чистой topic branch с явным подтверждением, ограниченными путями и восстановлением.
