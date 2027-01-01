<div align="center">
<img src="assets/readme/DAK-overview.svg" alt="Duck operating system overview — vector artwork" width="100%" />

# Duck — експериментальна операційна система x86_64

**Перевірювана основа ядра, нативні системні контракти та графічна оболонка Mora.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Architecture-x86__64-171717?style=for-the-badge" alt="x86_64" /> <img src="https://img.shields.io/badge/Kernel-C11-f0c94a?style=for-the-badge" alt="C11" /> <img src="https://img.shields.io/badge/Desktop-Mora-171717?style=for-the-badge" alt="Mora desktop" /> <img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>


Duck — проєкт розробки операційної системи з експериментальним шляхом завантаження x86_64, основою ядра на C11, версійованими нативними інтерфейсами, поетапними користувацькими службами, системними утилітами та графічною оболонкою **Mora**. Репозиторій DAK є основним інтеграційним деревом цих компонентів.

## Компоненти системи

- **Завантаження:** перевірка передавання керування Limine, налаштування стану машини, перевірка карти пам’яті, раннє виділення кадрів, основи paging і діагностика serial/framebuffer.
- **Нативні контракти:** DABI64 і версійовані інтерфейси завантаження, драйверів, служб, пакетів і можливостей.
- **Організація ядра:** Platform Core, Execution & Trust Core та Device & I/O Fabric об’єднують реєстр відповідальності з 55 підсистем.
- **Користувацький простір:** поетапний запуск служб, супервізія, IPC, телеметрія, відновлення й оновлення.
- **Стільниця Mora:** оболонка Qt 6 / C++20 з каталогом програм, робочими просторами, системними панелями та доком.
- **Федерація репозиторіїв:** власні програми поєднуються через явні контракти.

## Архітектура

BIOS / UEFI → Limine → перевірене передавання керування → ядро Duck → DABI64 → користувацькі служби → Mora та програми

<img src="assets/readme/dak-architecture-loop.gif" alt="Анімація архітектури ядра та служб Duck" width="100%" />

## Збирання та перевірка

Використовуйте окремі контури: тести браузерного/Mora-середовища на хості, нативні контракти й експериментальні автономні цілі ядра.

```sh
npm test

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure

make -C native kernel initramfs test services-test
make -C native compat-test
```

Для цілей CMake потрібні CMake 3.21+ і компілятор із підтримкою C11. Цілі ядра використовують налаштований нативний інструментарій, включно з Clang/LLD.

## Стан реалізації

Нативний шлях завантаження перебуває на експериментальному етапі Stage 1. Успішне збирання на хості або перевірка контракту не доводять наявності повноцінної завантажуваної ОС із готовою стільницею. Стан ядра, користувацького простору й оболонки відстежується окремо.

## Документація

- [Архітектура](ARCHITECTURE.md)
- [Стан реалізації](docs/IMPLEMENTATION_STATUS.md)
- [Посібник зі завантажувального образу](docs/BOOTABLE_IMAGE.md)
- [Системне ядро 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Федерація репозиторіїв](docs/REPOSITORY_FEDERATION.md)
- [Мапа трьох ядер](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Стандарт інтеграції](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## Керівник проєкту

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Ліцензія](LICENSE)

<img src="design-system/native-views-2027/dak-application-atlas.svg" alt="Атлас програм Duck — масштабована векторна графіка" width="100%" />
