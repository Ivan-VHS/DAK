# DAK — Sovereign Roadmap 2027.1

**Локальный срез единого портфельного плана.** Не является самостоятельной дорожной картой.  
**Канонический источник:** [Ivan-VHS/Reaper/SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
**Машинный реестр:** [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
**Локальная привязка:** [sovereign-roadmap.binding.v1.json](sovereign-roadmap.binding.v1.json)  
**Версия:** 2027.1 · **Репозиторий:** Ivan-VHS/DAK  
**Сгенерировано из SHA:** `cb5c60fa3ab946dc2e64e5469577fb77295b810a`

## Роль и границы

**Роль:** Experimental x86_64 operating system and Mora integration tree.  
**Фокус:** Limine boot path, C11 kernel, DABI64, kernel memory/process/syscall/capability services and Mora desktop.

- DAK is the only authority for privileged machine state.
- A host build is not proof of a bootable or complete OS; QEMU and hardware evidence are separate.
- Reaper policy files do not replace native kernel enforcement or drivers.
- Installation, flashing, partitioning, secure-boot and privileged deployment require approval and rollback.

## Единый порядок фаз

S0 — инвентаризация и консолидация → S1 — семантика и toolchain Reaper → S2 — межрепозиторные контракты и безопасная автоматизация → S3 — нативная система и hardware evidence → S4 — исследования и workbenches → S5 — движок и игра-клиент → S6 — релизы и независимая проверка.

Портфельный приоритет, зависимости и статус определяются только каноническим реестром Reaper. Локальный список ниже — фильтр задач с владельцем `dak`.

## Задачи этого репозитория

### DAK-001 — Qualify experimental x86_64 Limine boot and early kernel state
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** нет  
**Критерий приёмки:** host tests plus QEMU boot, memory-map and serial/framebuffer evidence

### DAK-002 — Close memory, process, scheduler and syscall/DABI64 paths
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-001  
**Критерий приёмки:** ring-3, page-table, context-switch, syscall ABI and failure rollback tests

### DAK-003 — Harden capability broker, VFS and service IPC boundaries
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-002  
**Критерий приёмки:** generation/revocation, path, permission, IPC bounds and recovery tests

### DAK-004 — Implement driver lifecycle with bounded DMA/IRQ/MMIO ownership
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-003, OPL-003  
**Критерий приёмки:** timeout/deadline, quiescence, revoke/unload and target-specific tests

### DAK-005 — Integrate user services, Mora, launcher and game-session contracts
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-003, HYR-001, POT-003  
**Критерий приёмки:** real service launch and UI integration; manifest/catalogue alone is not enough

### DAK-006 — Qualify DAK Mobile catalogue, adapters and native mobile OS target profiles
**Фаза:** S3 · **Статус:** planned · **Риск:** high  
**Зависимости:** DAK-001, DAK-002, DAK-003  
**Критерий приёмки:** the DAK mobile catalogue lists source, adapter status, supported scope and limitations; PWA/Android APK, emulator, physical-device port and bootable DAK ROM are reported separately; each adapter has explicit capabilities, provenance, offline/consent behavior and contract tests; a device target is selected only with unlock/restore proof and kernel/BSP provenance

### DAK-007 — Deliver trustworthy DAK installation, Secure Boot, update, recovery and release path
**Фаза:** S6 · **Статус:** planned · **Риск:** high  
**Зависимости:** DAK-002, DAK-003, DAK-004  
**Критерий приёмки:** UEFI installer, signed artifacts and controlled keys, A/B update slots, boot-success checks, rollback and data-preserving recovery are implemented and tested on disposable QEMU disks and declared devices; an ISO or host installer is not reported as a production installer

### DAK-008 — Maintain source-linked DAK system maturity and hardware evidence register
**Фаза:** S3 · **Статус:** planned · **Риск:** high  
**Зависимости:** DAK-001, DAK-002, DAK-003, DAK-004, DAK-005, DAK-006, DAK-007  
**Критерий приёмки:** every system domain has current boundary, source evidence and test paths that exist in the same commit; statuses distinguish native partial, policy-only, host-only and planned; dependency graph is acyclic; stale baseline snapshots are explicitly dated; host, QEMU and physical-device results remain separate

## Условия завершения

Задача получает статус **verified** только при наличии реализации на точном commit, свежих успешных обязательных checks и artifact/test evidence с SHA-256. Неизвестные, пропущенные или устаревшие проверки не считаются PASS. Технические спецификации и evidence-файлы остаются подчинёнными источниками; их наличие само по себе не означает выполнения задачи.

Изменение портфельного объёма, фаз, зависимостей и приоритетов производится в Reaper. До прохождения S2 удалённый автономный apply закрыт; локальные правки — только на чистой topic branch, с разрешёнными путями, явным одобрением и обратимым изменением.
