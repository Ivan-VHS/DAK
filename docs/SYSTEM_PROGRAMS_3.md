# Duck: три системные программы на Reaper

**Каталог:** `duck.system-programs.3.v1` · **Язык:** Reaper · **Цель:** Duck x86_64.

Вместо прежних 563 декларативных точек оставлены три узкие read-only программы с фиксированными ID и bounded-входами:

| ID | Программа | Нативная основа |
|---|---|---|
| `DKSYS-0018` | `boot-initramfs-verify` | `initramfs_validate()`, CPIO validator, включён в native kernel build |
| `DKSYS-0083` | `memory-physical-frames-verify` | `DAK_frame_allocator_accounting_valid()`, C11 frame allocator и CTest |
| `DKSYS-0215` | `network-firewall-rules-verify` | `dak_net_firewall_validate()`, firewall policy table и CTest |

## Что делает Reaper

- Проверяет уникальность каталога и наличие одной программы в каждом домене.
- Проверяет capability, положительный request ID, sequence и бюджет аргументов.
- Проверяет результат native CPIO-проверки: статус, число записей и размер архива.
- Проверяет согласованность `total/free/allocated/reserved/managed` страниц и размер страницы 4096 байт.
- Проверяет firewall rule snapshot: направление, match flags, IPv4, протокол, порт, ёмкость и дубликаты.
- Закрывает запрос при отсутствующей capability, неверной последовательности, неправильном снимке или превышении бюджета.

## Native boundary

Reaper получает уже скопированный и bounded snapshot. Он не читает kernel pointers, не вызывает C напрямую и не меняет память, сеть или устройства. Для фактического исполнения kernel-owned DABI64 adapter должен:
1. вывести identity и capability из kernel state;
2. вызвать соответствующий native provider и безопасно скопировать результат;
3. передать фиксированный snapshot в Reaper policy entrypoint;
4. вернуть результат только после повторной проверки authority и аудита.

Сейчас initramfs validator уже включён в native kernel image; frame allocator и firewall имеют C11 реализации и зарегистрированные CTest targets. Это подтверждает нативные основы, но не означает, что три DKSYS операции уже доступны через live DABI64 dispatcher. Статус каталога остаётся `policy-catalogued` до подключения этого маршрута.

## Проверка

Из корня репозитория после checkout закреплённого Reaper submodule:

```sh
PYTHONPATH=ecosystem/Reaper python -m reaper --check system/programs/reaper/system_programs_3.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --check tests/reaper/system_programs_3.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper tests/reaper/system_programs_3.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --engine vm tests/reaper/system_programs_3.rpr
```

Оба движка должны вывести `DUCK_SYSTEM_PROGRAMS_3:PASS`.
