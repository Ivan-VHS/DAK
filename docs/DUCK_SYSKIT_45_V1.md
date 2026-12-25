# Duck System Toolkit v1 — 45 системных утилит

**Источник:** Pytyliki Core v1, исходники `.ptl`  
**Целевой профиль:** Duck x86_64 / DABI64  
**Поставка в этом изменении:** каталог, схема, контракт provider и проверка целостности.  
**Исполнение в Duck:** пока не подключено.

## Что входит

В каталог добавлены 45 системных утилит в трёх исходных модулях по 15 функций:

| Модуль | Направление | Количество |
|---|---|---:|
| `system_observability.ptl` | Наблюдаемость процессов, памяти, файлов, сети, ELF/PE | 15 |
| `system_storage_runtime.ptl` | Хранилище, runtime-наблюдение, service, scheduler, io_uring | 15 |
| `system_events_security.ptl` | События, ACL/xattr, утечки, OOM, sysfs, boot/IRQ/clock | 15 |
| **Всего** | | **45** |

Перечень, исходные функции, provider-intrinsics и эффекты описаны в `catalogs/duck-native-system-tools.v1.json`.

## Архитектура

Каждая функция принимает opaque `system_capability`, ограниченный запрос `bytes` и caller-owned буфер `mut_bytes`, возвращает `result_usize`. Provider обязан перепроверять capability и конкретный tool ID при каждом вызове. Само упоминание capability в исходнике не предоставляет разрешение.

Все операции делятся на read-only inspection, bounded measure/event wait, simulation contract или dry-run plan. Утилиты с опасными по смыслу именами — `tmp-reaper`, `pagecache-dropper`, `cpu-affinity-pin`, `bin-patcher`, `xattr-sync`, `zombie-reaper-init` — сейчас создают только план/предпросмотр; удаление, запись, изменение affinity, сигнализация, запуск процессов и загрузка драйверов запрещены.

## Как подключить исходники

Сначала Pytyliki должен собираться и проходить три source-check теста. Затем DAK needs a qualified user-mode provider implementing the versioned capability contract, bounded IPC, error propagation, process isolation, audit and cancellation. Only after that should DABI64 lowering, ELF package generation, QEMU boot integration and Mora launch be enabled.

## Чёткая граница готовности

Эта поставка **не является 45 уже исполняемыми бинарными программами**. Pytyliki Core v1 пока выполняет парсинг, проверку типов и effects; code generation, runtime provider, DABI64 linkage and native launch are not implemented. Каталог в DAK не добавляет записи в Mora launcher и не объявляет программы установленными в работающей системе.

Проверки DAK подтверждают структуру каталога, 45 уникальных идентификаторов и связь каждой записи с одной из трёх исходных функций. Они не доказывают native execution.
