<!-- DAK README · Українська · top-tier repository identity v1 -->
<div align="center">
<img src="config/assets/readme/DAK-overview.svg" alt="DAK operating system overview — vector artwork" width="100%" />
<img src="config/assets/readme/dak-overview.svg" alt="DAK kernel and service architecture overview" width="100%" />
<img src="docs/design-system/native-views-2027/dak-application-atlas.svg" alt="DAK application atlas" width="100%" />

# DAK — експериментальна операційна система x86_64

**Перевірювана основа ядра, нативні системні контракти та графічна оболонка Mora.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Architecture-x86__64-171717?style=for-the-badge" alt="x86_64 architecture" />
<img src="https://img.shields.io/badge/Kernel-C11-d4af37?style=for-the-badge" alt="C11 kernel foundation" />
<img src="https://img.shields.io/badge/Desktop-Mora-171717?style=for-the-badge" alt="Mora desktop shell" />
</div>

## Огляд

DAK — інженерний проєкт операційної системи, побудований навколо експериментального шляху завантаження x86_64, основи ядра на C11, версійованих нативних інтерфейсів, поетапних служб простору користувача, системних утиліт і графічної оболонки Mora. Цей репозиторій є канонічним деревом інтеграції цих компонентів.

## Можливості системи

- Експериментальна основа завантаження: перевірка передавання керування Limine, стану машини, карти пам’яті, раннього розподілу кадрів, основ підкачування та послідовної/кадрової діагностики.
- Версійований DABI64 та інтерфейси завантаження, драйверів, служб, пакунків і можливостей.
- Три домени відповідальності ядра: Platform Core, Execution & Trust Core і Device & I/O Fabric.
- Поетапний запуск служб простору користувача, нагляд, IPC, телеметрія, відновлення та оновлення.
- Графічна оболонка Mora на Qt 6 / C++20 з каталогом застосунків, робочими просторами, панелями стану й доком.
- Рівень застосунків Reaper `.rpr` для системних політик, маніфестів пакунків/образів, рішень сумісності та міжрепозиторних процесів.

## Архітектура завантаження та служб

```text
BIOS / UEFI → Limine → перевірене передавання керування → ядро DAK → DABI64 → служби простору користувача → Mora та застосунки.
```

## Швидкий старт і перевірка

Перевірки на хості використовують npm, CMake 3.21+ і компілятор із підтримкою C11. Цілі ядра без стандартного середовища виконання використовують налаштований нативний інструментарій, зокрема Clang/LLD. Команди запускайте з кореня репозиторію.

```bash
npm test
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
make -C native kernel initramfs test services-test
make -C native compat-test
```

## Стан реалізації

Нативний шлях завантаження є експериментальною основою Stage 1. Успішне збирання на хості або тест контракту не доводить наявність повноцінної завантажуваної ОС із робочим графічним середовищем. Стан ядра, простору користувача й оболонки оцінюється окремо; актуальні докази наведено в документі стану реалізації.

## Архітектурна відповідальність

Ядро та платформні адаптери залишаються нативними. Reaper відповідає за системні політики та оркестрацію служб простору користувача через версійовані контракти DABI64 і нативні інтерфейси. Mora є графічною оболонкою, а не заміною перевіреної реалізації ядра чи служб.

## Документація

- [Architecture](docs/ARCHITECTURE_2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Repository federation](docs/REPOSITORY_FEDERATION.md)
- [Three-core kernel map](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Sovereign integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## Хостові й нативні перевірки

Host tests and native freestanding targets are separate verification lanes. Passing one lane does not certify the others; retain the relevant build and test output with each implementation claim.

## Участь і ліцензія

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). DAK maturity claims are limited to documented and tested implementation slices.</sub>
