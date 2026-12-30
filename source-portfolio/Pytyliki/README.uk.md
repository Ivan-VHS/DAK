# Pytyliki

<p align="center"><strong>Нативна C11-робоча станція для діагностики хоста, обмежених вимірювань та Embedded C.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/pytyliki-workstation-preview.svg" alt="Візуальне прев’ю Pytyliki Workbench" width="100%"></p>

[![C11 CI](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml) [![Desktop build](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml) [![CodeQL](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml)

## Мапа проєкту

[Відкрити інтерактивну мапу проєкту](https://cdn.jsdelivr.net/gh/Ivan-VHS/Pytyliki@main/PROJECT_ATLAS.html) · [Машиночитаний маніфест](project-atlas/atlas.json) · [Збірка та перевірка мапи](tools/project_atlas.py)

## Про проєкт

Pytyliki поєднує нативне ядро на C11, інструменти діагностики хоста, обмежені бенчмарки та настільну Workbench для Windows. Робоче середовище Embedded C підключає зовнішні toolchain-комплекти.

## Можливості

- Читання топології CPU, пам’яті та заявлених можливостей ISA.
- Обмежені вимірювання CPU, пам’яті й числових задач із контрольними сумами.
- Виведення результатів у версіонованому форматі JSON pytyliki.report.v1.
- Робота з Embedded C-проєктами, цілями збірки та звітами пам’яті лінкера.

## Збірка й тести

Потрібні CMake та компілятор C11 (GCC, Clang або MSVC).

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
~~~

## Статус

Фронтенд Pytyliki Core — обмежений bootstrap-парсер і перевірка типів, а не готові нативні компілятор і runtime. Приклади Embedded MMIO/DMA є тестовими моделями; фізичного програматора та драйвера немає. Результати вимірювань стосуються лише перевіреного хоста й конкретного запуску.

**Докладніше:** [Архітектура](docs/ARCHITECTURE.md) · [Межі можливостей](docs/FEATURES.md) · [Посібник Workbench](docs/EMBEDDED_WORKBENCH_V1.md) · [Релізи](https://github.com/Ivan-VHS/Pytyliki/releases) · [Ліцензія](LICENSE) · [Ліцензування та співпраця](LICENSING_AND_COLLABORATION.md)
