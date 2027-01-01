# Архитектурная карта — DAK

Экспериментальная x86_64-операционная система с разделёнными слоями загрузки, ядра, ABI, userspace и оболочек.

## Слои и порядок развития
| Слой | Доказательство готовности |
|---|---|
| Boot chain | Проверяемый handoff, boot log, эмулятор/железо и commit SHA. |
| Kernel substrate | Отдельные тесты CPU init, физической/виртуальной памяти, прерываний и scheduler. |
| Syscall / DABI64 | Стабильные ABI-контракты, аргументы, ошибки и conformance tests. |
| ELF / runtime | Проверяемый loader, relocations, memory map, stack, argv/env и entry dispatch. |
| Userspace / VFS | Реальные процессы, файловые контракты и system calls. |
| MORA shell / compositor | Графическая сессия и окна; не является доказательством готовности ядра. |
| Host web/PWA surfaces | Демонстрационные host-приложения; не выдавать за native kernel facilities. |

## Архитектурные правила
- Каждый этап boot имеет собственные критерии, лог и fail-fast диагностику.
- Драйверный ABI, GPU acceleration и desktop session маркируются по степени реализации отдельно.
- Native toolchain и Reaper integration разделяются по слоям: frontend, object generation, loader/runtime и ABI.
- Не переносить приложение в ядро только ради общего названия; ядро содержит минимальные механизмы и системные контракты.
- Указывать целевой x86_64 эмулятор/платформу и реальные ограничения оборудования.