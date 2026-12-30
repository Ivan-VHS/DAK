# Duck — 563 системные программы на Pytyliki

**Каталог:** `catalogs/duck-system-programs.v1.json`  
**Схема:** `schemas/duck-system-programs.v1.schema.json`  
**Цель:** x86_64 / DABI64  
**Native ABI:** `duck.system-tool.v1`

## Что внесено

Создан единый стабильный каталог из **563 системных утилит**: файловая система, хранилища, процессы, память, CPU, сеть, безопасность, устройства, службы, диагностика, пакеты, архивы, окружение, shell, разработка, виртуализация, питание и наблюдаемость.

Каждая запись содержит стабильный ID, команду, назначение, планируемый путь Pytyliki-исходника, целевой путь пакета, требуемые capabilities, эффекты, режим запуска и бюджет ресурсов.

## Честный статус реализации

Каталог пока является **спецификацией**, а не набором 563 исполняемых программ:

| Показатель | Текущее значение |
|---|---:|
| Записей каталога | 563 |
| Pytyliki source-файлов в этом пакете | 0 |
| Скомпилированных программ | 0 |
| Интегрированных в Duck | 0 |
| Установленных бинарников | 0 |

В текущем Pytyliki Core есть ограниченный parser/type-checker для bootstrap-подмножества; полноценный native compiler/backend/runtime для этого набора не подтверждён. Поэтому записи не получают статусы `implemented`, `integrated` или `installed`. Для реального запуска нужен квалифицированный backend и тесты конкретного target.

## Языковая и системная граница

- Pytyliki предоставляет bounded native mechanisms и host/processor/device-facing primitives.
- Duck владеет OS-specific интеграцией, DABI64, capability admission, user-space packaging и поведением системы.
- Reaper остаётся владельцем общей application policy, service contracts и orchestration; каталог не переносит эти обязанности в Pytyliki.
- Наличие записи или capability в каталоге не выдаёт полномочия и не запускает программу.

## Правила безопасности

- По умолчанию только inspect-only; операции с изменением состояния начинаются как plan-only.
- Все операции проверяют capability в Duck, scope и бюджет ресурсов.
- Изменения требуют отдельного подтверждения оператора; привилегированные операции — отдельного узкого полномочия.
- Никакого shell interpolation или неявного исполнения импортированного исходника.
- MMIO, DMA, firmware и kernel writes не включаются без target-specific backend, авторизации и восстановления.

## Следующая реализационная очередь

1. Завершить Pytyliki semantic lowering и backend для x86_64/DABI64, не объявляя синтаксис готовым кодом.
2. Реализовать общий process entry, argv/env, typed system calls, cancellation и лимиты через явные Duck contracts.
3. Взять первый вертикальный срез read-only: `sysmon-pulse`, `fd-watch`, `proc-env-dump`, `page-size-probe`, `usb-tree-dump`.
4. Добавлять остальные утилиты небольшими группами с conformance, malformed-input, boundary и QEMU/host evidence.
5. Только после target tests собирать пакет в `/usr/libexec/duckos/system-tools/` и включать его в образ Duck.

Проверка каталога: `python tools/validate_duck_system_programs.py`.
