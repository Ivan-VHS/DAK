# DAK: проєкт нативної операційної системи

> DAK — інженерний проєкт операційної системи на основі C11 kernel foundation, нативних системних контрактів і графічного середовища Mora.

[English](README.md) · **Українська** · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Огляд проєкту

DAK об'єднує низькорівневу системну основу та користувацьке графічне середовище в одному OS-проєкті. Репозиторій містить C11-компоненти завантаження й ядра, контракти пам'яті та підсистем, нативні служби й драйвери, інтеграцію застосунків і desktop shell Mora.

## Основні напрями

## BAV — єдиний контур безпеки

BAV (Beelzebub AntiVirus) — єдиний продукт безпеки DAK: сканування файлів, firewall, нативні події, аудит репозиторіїв і захисні політики застосунків. Freestanding-ядро лінкує IPv4/IPv6 policy та RX/TX firewall gates драйвера E1000, але фізичне підключення NIC залишається закритим до появи кваліфікованого DMA/IOMMU provider і RX poll worker. Boot VFS підключає перевірки open/write та bounded file-event journal; DABI64 ELF execute gate збирається окремо, але ще не є активним шляхом запуску процесів Stage 1. Process-scoped broker перевіряє PID/generation і відкликає грант після завершення процесу, однак автентифікований IPC BAV/Mora ще не підключено. .bav verifier працює fail-closed без налаштованого signature provider, publisher trust store, перевірки відповідності полів підписаним байтам і постійного anti-rollback сховища. Межі повноважень і типів доказів збережено. Див. [статус BAV](docs/BAV_UNIFIED_RELEASE.md) та [інтеграцію в ядро](docs/BAV_KERNEL_INTEGRATION_V1.md).


## 3. 🩸 СПЕЦИФІКАЦІЯ КРИВАВОГО ПАКТУ

## Поточний стан розробки

DAK — кодова база операційної системи, що активно розвивається. Успішне збирання foundation-цілей через CMake не дорівнює повноцінному завантажуваному релізу ОС. Апаратну підтримку, служби ядра, графіку, драйвери та повний desktop stack слід оцінювати за окремим станом реалізації й інтеграції.

## Збирання нативної основи

Потрібні CMake 3.21 або новіший і компілятор C11.

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Ці команди збирають і тестують налаштовані нативні foundation-цілі; вони не означають створення повного інсталяційного образу ОС.

## Архітектура та дизайн

- [Дизайн-система Mora](MORA_DESIGN_SYSTEM.md)
- [Архітектура](ARCHITECTURE.md)
- [Ієрархія проєкту](project-hierarchy.v1.json)
- [Початок роботи](GETTING_STARTED.md)

## Участь і ліцензія

Дивіться [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) та [LICENSE](LICENSE).
