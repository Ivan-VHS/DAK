# DAK — Sovereign Roadmap 2027.1

**Локальный срез единого портфельного плана; не самостоятельная дорожная карта.**  
Канонический источник: [Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
Машинный реестр: [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
Локальная привязка: [sovereign-roadmap.binding.v1.json](sovereign-roadmap.binding.v1.json)  
Репозиторий: Ivan-VHS/DAK · SHA источника `c34b5f187a8f27f731089bf490698934e52e8b80`

## Роль и границы

**Experimental x86_64 operating system and Mora integration tree**  
Limine boot path, C11 kernel, DABI64, kernel memory/process/syscall/capability services and Mora desktop.

- DAK is the only authority for privileged machine state.
- A host build is not proof of a bootable or complete OS; QEMU and hardware evidence are separate.
- Reaper policy files do not replace native kernel enforcement or drivers.
- Installation, flashing, partitioning, secure-boot and privileged deployment require approval and rollback.

## Единый порядок фаз

S0 — инвентаризация → S1 — Reaper semantics/toolchain → S2 — безопасная автоматизация и SVG quality gate → S3 — OS/hardware evidence → S4 — research/workbenches → S5 — game engine/game → S6 — releases/independent verification.

## Задачи владельца

### DAK-001 — Qualify experimental x86_64 Limine boot and early kernel state
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** нет  
**Приёмка:** host tests plus QEMU boot, memory-map and serial/framebuffer evidence

### DAK-002 — Close memory, process, scheduler and syscall/DABI64 paths
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-001  
**Приёмка:** ring-3, page-table, context-switch, syscall ABI and failure rollback tests

### DAK-003 — Harden capability broker, VFS and service IPC boundaries
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-002  
**Приёмка:** generation/revocation, path, permission, IPC bounds and recovery tests

### DAK-004 — Implement driver lifecycle with bounded DMA/IRQ/MMIO ownership
**Фаза:** S3 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-003, OPL-003  
**Приёмка:** timeout/deadline, quiescence, revoke/unload and target-specific tests

### DAK-005 — Integrate user services, Mora, launcher and game-session contracts
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DAK-003, HYR-001, POT-003  
**Приёмка:** real service launch and UI integration; manifest/catalogue alone is not enough

### DAK-006 — Qualify DAK Mobile catalogue, adapters and native mobile OS target profiles
**Фаза:** S3 · **Статус:** planned · **Риск:** high  
**Зависимости:** DAK-001, DAK-002, DAK-003  
**Приёмка:** the DAK mobile catalogue lists source, adapter status, supported scope and limitations; PWA/Android APK, emulator, physical-device port and bootable DAK ROM are reported separately; each adapter has explicit capabilities, provenance, offline/consent behavior and contract tests; a device target is selected only with unlock/restore proof and kernel/BSP provenance

### DAK-007 — Deliver trustworthy DAK installation, Secure Boot, update, recovery and release path
**Фаза:** S6 · **Статус:** planned · **Риск:** high  
**Зависимости:** DAK-002, DAK-003, DAK-004  
**Приёмка:** UEFI installer, signed artifacts and controlled keys, A/B update slots, boot-success checks, rollback and data-preserving recovery are implemented and tested on disposable QEMU disks and declared devices; an ISO or host installer is not reported as a production installer

### DAK-008 — Maintain source-linked DAK system maturity and hardware evidence register
**Фаза:** S3 · **Статус:** planned · **Риск:** high  
**Зависимости:** DAK-001, DAK-002, DAK-003, DAK-004, DAK-005, DAK-006, DAK-007  
**Приёмка:** every system domain has current boundary, source evidence and test paths that exist in the same commit; statuses distinguish native partial, policy-only, host-only and planned; dependency graph is acyclic; stale baseline snapshots are explicitly dated; host, QEMU and physical-device results remain separate

## Глобальное правило SVG

Каждый SVG во всех репозиториях должен быть не менее 209920 байт (205 × 1024). Файл остаётся валидным, визуальный результат и доступность сохраняются; увеличивать размер бессмысленным padding запрещено. Проверку и критерии ведёт RPR-014 в каноническом реестре.

## Завершение

verified требует реализации на точном commit, свежих обязательных checks и artifact/test evidence с SHA-256. Отсутствующие, пропущенные или устаревшие проверки не считаются PASS. Приоритеты, зависимости и статус меняются только в каноническом реестре Reaper.
