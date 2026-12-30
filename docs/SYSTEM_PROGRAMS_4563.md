# Duck: 4,563 системные программы на Reaper

**Каталог:** duck.system-programs.4563.v1 · **Язык:** Reaper · **Система:** Duck OS.

Пакет расширяет прежний каталог из 563 записей до **4 563 индивидуально вызываемых Reaper-функций**. Исходный модуль содержит отдельную экспортируемую точку входа duck_sys_... на каждую запись, общий capability-gated admission, поиск по стабильному ID и подсчёт по доменам.

## Состав

| Домен | Программ |
|---|---:|
| boot — Загрузка | 198 |
| process — Процессы | 206 |
| scheduler — Планировщик и потоки | 198 |
| memory — Память | 202 |
| filesystem — Файловые системы | 206 |
| storage — Накопители | 204 |
| device — Устройства и драйверы | 202 |
| network — Сеть | 208 |
| security — Безопасность | 206 |
| identity — Пользователи и доступ | 196 |
| ipc — Межпроцессное взаимодействие | 194 |
| services — Системные службы | 198 |
| logging — Журналы и наблюдаемость | 204 |
| diagnostics — Диагностика | 206 |
| packages — Пакеты и обновления | 198 |
| power — Питание и температура | 192 |
| virtualization — Виртуализация | 196 |
| toolchain — Инструменты разработки | 198 |
| recovery — Резервирование и восстановление | 196 |
| desktop — Mora и рабочий стол | 198 |
| locale — Локаль и время | 190 |
| configuration — Конфигурация системы | 188 |
| compatibility — Совместимость | 179 |
| **Всего** | **4 563** |

Новые 4 000 записей добавляют read-only операции compare, measure, summarize, forecast, explain и enumerate для 29 классов системных объектов в каждом домене. Первые 563 ID сохранены; новые записи занимают диапазон DKSYS-0564…DKSYS-4563.

## Файлы

- system/programs/reaper/system_programs_4563.rpr — каталог и 4 563 экспортируемые Reaper entrypoints.
- catalogs/duck-system-programs-4563.v1.json — полный машиночитаемый каталог.
- schemas/duck-system-programs-4563.v1.schema.json — строгая JSON Schema.
- tests/reaper/system_programs_4563.rpr — проверки границ, доменов, вызовов и capability denial.
- native/reaper/include/dak/system_programs.h и native/reaper/src/system_programs.c — C17 валидатор request ABI.
- tests/test_system_programs_4563.py и tests/test_system_programs_4563.c — проверки каталога и native ABI.

## Контракт исполнения

Все добавленные записи имеют эффект read и capability system.<domain>.read. Reaper проверяет capability, бюджет аргументов, request ID и sequence. Успешный результат имеет статус native-adapter-required.

C17 companion проверяет ABI, ID в диапазоне 1–4 563, request ID, sequence, предел аргументов и зарезервированное поле. Он не вызывает syscalls и не исполняет системные действия.

Наличие 4 563 Reaper entrypoints не означает наличие 4 563 нативных бинарных утилит. Реальные операции должны выполнять зарегистрированные native providers Duck, которые повторно получают identity из ядра, авторизуют capability, проверяют параметры и ведут audit. Неизвестный или отсутствующий provider не считается доступным.

## Проверка

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
PYTHONPATH=ecosystem/Reaper python -m reaper --check system/programs/reaper/system_programs_4563.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper tests/reaper/system_programs_4563.rpr
python -m unittest discover -s tests -p 'test_system_programs_4563.py' -v
~~~

Зрелость каталога, исполняемость Reaper runtime и наличие нативных providers учитываются раздельно.
