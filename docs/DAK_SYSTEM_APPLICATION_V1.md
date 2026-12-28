# DAK System — единое системное приложение v1

**Продукт:** DAK OS  
**Приложение:** `DAK System` (`dak-system`)  
**Модель:** одно приложение, одно окно, 22 внутренних раздела  
**Политика:** Reaper · read-only by default  
**Исполнительная основа:** три существующих kernel cores и единый registry 55 подсистем

## Архитектура

22 системных направления больше не представлены как отдельные системные приложения или независимые владельцы. Они собраны в одном приложении Mora/DAK Desktop с единым manifest `mora/dak-system-app.v1.json`, общими фильтрами, единым состоянием зрелости и общей Reaper policy `mora/system_app_policy.rpr`.

| Владелец | Область | Число низкоуровневых подсистем |
|---|---|---:|
| Platform Core | Firmware, boot, CPU, memory, scheduler foundations | 15 |
| Execution & Trust Core | Process execution, ABI, capabilities, credentials | 15 |
| Device & I/O Fabric | Devices, storage, network, graphics, services, recovery | 25 |

Это не три отдельные ОС и не ещё одно ядро. 22 раздела — пользовательская системная поверхность; 55 kernel subsystem IDs остаются низкоуровневым lifecycle registry. Каждая карточка имеет ровно одного владельца из трёх ядер.

## 22 раздела одного приложения

1. Firmware и UEFI/GPT
2. Ранний bootstrap
3. Ядро, планировщик и SMP
4. Менеджер памяти
5. HAL и системные шины
6. Базовые драйверы
7. VFS и файловые системы
8. Init и сервисный супервизор
9. Безопасность и изоляция
10. Syscall и DABI64
11. Сетевой стек
12. Графика и мультимедийная граница
13. Пакетный менеджер
14. Live и Rescue
15. Разметка дисков
16. Установщик и deploy engine
17. Детектор оборудования
18. OOBE и первичная настройка
19. QA и совместимость
20. Стресс-тесты и recovery
21. Secure Boot
22. Сборочный конвейер

Каждый раздел в manifest несёт стабильный ID, slug, core owner, maturity, capability label, техническое описание, доказательные source paths и следующий проверяемый gate.

## Единая UI

- Одно приложение `dak-system` в каталоге Mora; прежняя карточка `system-tools` переименована и поглощена.
- Нативный Qt-интерфейс и браузерная панель читают один и тот же manifest.
- Поиск, фильтр по kernel core, выбранный раздел и его доказательства работают внутри одного окна.
- Разделы доступны для чтения и просмотра evidence; реестр не выдаёт право на привилегированную операцию.
- Нативные действия требуют отдельно реализованного host adapter, действующего capability grant и тестов. Неизвестные операции запрещаются.

## Границы реализации

Maturity labels отражают именно текущий source/runtime evidence, а не желаемое состояние. Наличие исходника, Reaper-контракта, UI или CTest target не считается полной системной реализацией и не доказывает аппаратную квалификацию.

- Встроенные источники ядра и действующие build paths отмечены как partial.
- Policy-only и contract-only компоненты не представлены как исполняемые драйверы/сервисы.
- Полноценные AP/SMP, ring-3, persistent block/filesystem, PID 1, package transaction backend, Secure Boot key custody и physical hardware matrix остаются отдельными gates.
- Графический раздел содержит только display/compositor boundary. Аудио и DSP остаются во внешнем владельце **VentuSample**; аудиомодуль в ядро DAK не переносится.

## Проверки

`tools/validate_dak_system_app.py` проверяет 22 уникальных раздела, единственного владельца на запись, существование evidence paths, согласованность Mora registry, C++/browser entrypoints и Reaper routing.

Reaper conformance checks проверяют:
- ровно 22 section IDs и отсутствие дублей;
- соответствие core owner;
- read-only просмотр и evidence;
- fail-closed поведение для boot, partition, format, install, flash, driver load, capability mutation и build execution;
- запрет неизвестных section IDs/actions.

Нативный Mora self-test должен открыть `dak-system`, загрузить manifest и обнаружить ровно 22 строки в одном окне.
