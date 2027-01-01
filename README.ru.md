<div align="center">
<img src="assets/readme/DAK-overview.svg" alt="Duck operating system overview — vector artwork" width="100%" />

# Duck — экспериментальная операционная система x86_64

**Проверяемая основа ядра, нативные системные контракты и графическая оболочка Mora.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Architecture-x86__64-171717?style=for-the-badge" alt="x86_64" /> <img src="https://img.shields.io/badge/Kernel-C11-f0c94a?style=for-the-badge" alt="C11" /> <img src="https://img.shields.io/badge/Desktop-Mora-171717?style=for-the-badge" alt="Mora desktop" /> <img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>


Duck — проект разработки операционной системы с экспериментальным путём загрузки x86_64, основой ядра на C11, версионированными нативными интерфейсами, поэтапными пользовательскими службами, системными утилитами и графической оболочкой **Mora**. Репозиторий DAK является основной интеграционной площадкой этих компонентов.

## Компоненты системы

- **Загрузка:** проверка передачи управления Limine, настройка состояния машины, проверка карты памяти, раннее выделение кадров, основы paging и диагностика serial/framebuffer.
- **Нативные контракты:** DABI64 и версионированные интерфейсы загрузки, драйверов, служб, пакетов и возможностей.
- **Организация ядра:** Platform Core, Execution & Trust Core и Device & I/O Fabric объединяют реестр ответственности из 55 подсистем.
- **Пользовательское пространство:** поэтапный запуск служб, супервизия, IPC, телеметрия, восстановление и обновления.
- **Рабочий стол Mora:** оболочка Qt 6 / C++20 с каталогом приложений, рабочими пространствами, системными панелями и доком.
- **Федерация репозиториев:** собственные приложения связываются через явные контракты.

## Архитектура

BIOS / UEFI → Limine → проверенная передача управления → ядро Duck → DABI64 → пользовательские службы → Mora и приложения

<img src="assets/readme/dak-architecture-loop.gif" alt="Анимация архитектуры ядра и служб Duck" width="100%" />

## Сборка и проверка

Используйте отдельные контуры: тесты браузерной/Mora-среды на хосте, нативные контракты и экспериментальные автономные цели ядра.

```sh
npm test

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure

make -C native kernel initramfs test services-test
make -C native compat-test
```

Для целей CMake требуются CMake 3.21+ и компилятор с поддержкой C11. Цели ядра используют настроенный нативный инструментарий, включая Clang/LLD.

## Статус реализации

Нативный путь загрузки находится на экспериментальном этапе Stage 1. Успешная сборка на хосте или проверка контракта не доказывает наличие полноценной загружаемой ОС с готовым рабочим столом. Состояние ядра, пользовательского пространства и оболочки отслеживается отдельно.

## Документация

- [Архитектура](ARCHITECTURE.md)
- [Статус реализации](docs/IMPLEMENTATION_STATUS.md)
- [Руководство по загрузочному образу](docs/BOOTABLE_IMAGE.md)
- [Системное ядро 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Федерация репозиториев](docs/REPOSITORY_FEDERATION.md)
- [Карта трёх ядер](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Стандарт интеграции](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## Ведущий проекта

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Лицензия](LICENSE)

<img src="design-system/native-views-2027/dak-application-atlas.svg" alt="Атлас приложений Duck — масштабируемая векторная графика" width="100%" />
