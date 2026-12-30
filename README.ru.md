# Duck — экспериментальная архитектура операционной системы x86-64

<!-- README_LANGUAGE_SWITCHER -->
**Языки:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Карта проектов: [единый каталог проектов Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

[English](README.md) · [Українська](README.uk.md) · **Русский** · [简体中文](README.zh-CN.md)

## Обзор проекта

DAK объединяет низкоуровневую системную основу и пользовательскую графическую среду в одном OS-проекте. Репозиторий содержит C11-компоненты загрузки и ядра, контракты памяти и подсистем, нативные службы и драйверы, интеграцию приложений и desktop shell Mora.

## Основные направления

- Метаданные загрузки, инварианты ядра и регистрация подсистем.
- Библиотеки C11 для управления памятью, дескрипторов прерываний и системных интерфейсов.
- Нативный ABI, пакеты, службы и интеграция драйверов.
- Mora — общая графическая оболочка и точка входа в приложения.
- Приложения и платформенные компоненты внутри репозитория ОС.

## Текущий статус разработки

DAK — активно развиваемая кодовая база операционной системы. Успешная сборка foundation-целей через CMake не равна полноценному загружаемому релизу ОС. Поддержку оборудования, службы ядра, графику, драйверы и полный desktop stack следует оценивать по отдельному состоянию реализации и интеграции.

## Сборка нативной основы

Требуются CMake 3.21 или новее и компилятор C11.

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Эти команды собирают и тестируют настроенные нативные foundation-цели; они не означают создание полного установочного образа ОС.

## Архитектура и дизайн

- [Дизайн-система Mora](MORA_DESIGN_SYSTEM.md)
- [Архитектура](ARCHITECTURE.md)
- [Иерархия проекта](project-hierarchy.v1.json)
- [Начало работы](GETTING_STARTED.md)

## Участие и лицензия

Сборка экосистемного preview-образа:

```sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
```

Точные аргументы каждого скрипта доступны через `--help`; см. [инструменты загрузки](boot/README.md) и [свидетельства bootable image](docs/BOOTABLE_IMAGE.md). Сборка ISO сама по себе не доказывает успешную загрузку — должен пройти соответствующий QEMU gate.

## Что ещё не реализовано

Текущее ядро Stage 1 не запускает процессы, supervisor сервисов, файловую систему, user mode, драйверный runtime или сессию Mora. Ещё предстоит реализовать либо квалифицировать: полноценное управление виртуальной памятью и адресными пространствами, модель процессов, syscall ABI, kernel-enforced проверки capabilities, scheduler, timer/IRQ-маршрутизацию, изоляцию устройств и драйверов, storage, network, графический/аудиостек, установщик и desktop-сессию, принадлежащую ядру.

Контракты Reaper для installer, package manager, updates и driver runtime пока принимают решения уровня plan-only. Они не записывают диски, не устанавливают пакеты, не загружают драйверы, не меняют firmware, не выполняют DMA и не переключают boot slots. Исполнение на хосте не является исполнением ядром.

Первая целевая архитектура — **x86-64 Intel/AMD**. Elbrus сохраняется как совместимый трек; это не означает наличия готового backend, загрузочного образа или физической матрицы испытаний. Не заявляются Secure Boot, квалификация на физическом оборудовании и полноценная устанавливаемая desktop OS.

## Визуальная галерея Mora и экосистемы

**Текущие previews desktop и mobile:**

![Текущая desktop shell Duck](assets/screenshots/dak-desktop.png)

![Текущая mobile shell Duck](assets/screenshots/dak-mobile.png)

Старые браузерные screenshots ниже приведены только как исторические reference и не описывают текущую desktop-сборку.

В репозитории присутствуют визуальные материалы прежней браузерной оболочки и четырёх федеративных рабочих сред. Изображения `dak-*.webp` ниже — **снимки прежнего браузерного preview**, а не интерфейса новой нативной оболочки Mora на Qt 6. Проверенный снимок текущей нативной Mora пока не добавлен в репозиторий, поэтому я не выдаю старый preview за новый интерфейс.

### Браузерный reference preview — прежняя версия

![Прежний браузерный desktop preview DAK](assets/readme/dak-desktop.webp)

![Прежний preview launcher DAK](assets/readme/dak-launcher.webp)

![Прежний preview быстрых настроек DAK](assets/readme/dak-quick-settings.webp)

![Прежний preview окна приложения DAK](assets/readme/dak-app-window.webp)

### Интерфейсы федеративных рабочих сред

Это снимки приложений соседних проектов, работающих как инструменты хостовой ОС; они не являются окнами ядра или свидетельством наличия kernel-owned desktop session.

![Интерфейс Reaper Studio](projects/reaper/assets/screenshots/reaper-studio.png)

![Интерфейс рабочей станции Pytyliki](projects/pytyliki/assets/screenshots/pytyliki-workstation.png)

![Интерфейс рабочей среды OPlague](projects/oplague/assets/screenshots/oplague-workbench.png)

![Интерфейс VentuSample Studio](projects/ventusample/assets/screenshots/ventusample-studio.png)

## Федерация экосистемы

Четыре соседних проекта закреплены точными Git-коммитами в [манифесте федерации](federation/repositories.v1.json). Они сохраняют независимое владение исходниками, лицензии и циклы выпуска.

| Проект | Роль | Граница |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Системный язык и контракты политик | Нативный компилятор/backend и привилегированное исполнение остаются частичными |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Обнаружение процессора, ограниченные измерения и нативная инспекция | Host-workstation; аппаратная инспекция только на чтение |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Свидетельства об устройствах и драйверах | User-space инспекция; без установки или исполнения драйверов |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Процедурные сэмплы и офлайн-обработка аудио | Host-side offline audio |

Закрепление версии исходников не передаёт право собственности. При распространении сохраняйте лицензии и уведомления каждого проекта. Бинарники в release payload не являются бинарниками ядра.

## Карта проекта

| Тема | Нормативный документ |
|---|---|
| Системная архитектура и ответственность | [Архитектура](docs/ARCHITECTURE.md) |
| Инварианты и границы ядра | [Архитектура ядра v2](docs/DAK_KERNEL_ARCHITECTURE_V2.md) |
| Свидетельства текущей реализации | [Статус реализации](docs/IMPLEMENTATION_STATUS.md) |
| Сборка и QEMU-проверка Stage 1 | [Загрузочный образ](docs/BOOTABLE_IMAGE.md) · [Boot tooling](boot/README.md) |
| Политики Reaper и нативные сервисы | [Системные сервисы v1](docs/DAK_SYSTEM_SERVICES_V1.md) |
| Host-native desktop | [DAK Desktop](docs/DAK_DESKTOP.md) |
| Интерфейсы и модель desktop-объектов | [Контракт DABI64 desktop](docs/DABI64_DESKTOP_HOST_V1.md) |
| Закреплённые интеграции | [Manifest federation](federation/repositories.v1.json) |
| Математические инварианты | [Математический индекс](math/README.md) |
| Архитектурные решения | [ADR](docs/adr/README.md) |

## Участие и юридический статус

Перед изменением архитектуры, входов сборки или интерфейсов прочитайте [CONTRIBUTING.md](CONTRIBUTING.md), [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) и [DEPENDENCIES.md](DEPENDENCIES.md). Сообщения об уязвимостях направляйте через [SECURITY.md](SECURITY.md).

**Статус лицензии:** в корне DAK нет файла `LICENSE` и общей лицензии проекта. Публичная видимость не даёт прав на распространение. Федеративные проекты сохраняют собственные лицензии; нельзя менять их условия или распространять их материалы за пределами соответствующих разрешений. См. [статус лицензирования](docs/LICENSING_STATUS.md).

## Материалы для новых участников

- [Начало работы](GETTING_STARTED.ru.md)
- [Частые вопросы](FAQ.ru.md)

## Полнота инженерной организации репозитория
Карта приёмки проекта по шкале 0→100: [профиль инженерной полноты](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md). Машинный контракт путей и workflow: [repository-completeness.v1.json](repository-completeness.v1.json). Проверка запускается командой `python tools/verify_repository_completeness.py`.
