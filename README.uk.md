<!-- DAK README · Українська · top-tier repository identity v1 -->
<!-- DAK / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="DAK editorial identity cover" width="100%" />
<h1>DAK — експериментальна операційна система x86_64</h1>
<p><strong>Перевірювана основа ядра, нативні системні контракти та графічна оболонка Mora.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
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

## Візуальна айдентика та докази

Обкладинка — типографічний бренд-матеріал, а не скриншот запущеної збірки DAK. Наявні атласи й архітектурні зображення залишаються концептами або системними схемами, доки їх не буде прив’язано до знімка виконуваної збірки. Справжній кадр робочого столу має зазначати boot image або маніфест збірки, коміт, профіль машини, графічний бекенд і сесію захоплення. Успішне завантаження ядра, host-тести й desktop-сесія — окремі твердження, їх не можна зводити до одного бейджа.

---

> 以稳固为基，以秩序为本。
