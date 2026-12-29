# Pytyliki

<p align="center"><strong>Нативная C11-рабочая станция для диагностики хоста, ограниченных измерений и Embedded C.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/pytyliki-workstation-preview.svg" alt="Визуальное превью Pytyliki Workbench" width="100%"></p>

[![C11 CI](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml) [![Desktop build](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml) [![CodeQL](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml)

## Карта проекта

[Открыть интерактивную карту проекта](https://cdn.jsdelivr.net/gh/Ivan-VHS/Pytyliki@main/PROJECT_ATLAS.html) · [Машиночитаемый манифест](project-atlas/atlas.json) · [Сборка и проверка карты](tools/project_atlas.py)

## О проекте

Pytyliki объединяет нативное ядро на C11, инструменты диагностики хоста, ограниченные бенчмарки и настольную Workbench для Windows. Рабочая среда Embedded C подключает внешние toolchain-комплекты.

## Возможности

- Чтение топологии CPU, памяти и заявленных ISA-возможностей.
- Ограниченные измерения CPU, памяти и численных задач с контрольными суммами.
- Вывод результатов в версионированном формате JSON pytyliki.report.v1.
- Работа с Embedded C-проектами, целями сборки и отчётами памяти линкера.

## Сборка и тесты

Нужны CMake и компилятор C11 (GCC, Clang или MSVC).

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
~~~

## Статус

Фронтенд Pytyliki Core — ограниченный bootstrap-парсер и проверка типов, а не готовые нативные компилятор и runtime. Примеры Embedded MMIO/DMA являются тестовыми моделями; физического программатора и драйвера нет. Результаты измерений относятся только к проверенному хосту и конкретному запуску.

**Подробнее:** [Архитектура](docs/ARCHITECTURE.md) · [Границы возможностей](docs/FEATURES.md) · [Руководство Workbench](docs/EMBEDDED_WORKBENCH_V1.md) · [Релизы](https://github.com/Ivan-VHS/Pytyliki/releases) · [Лицензия](LICENSE) · [Лицензирование и сотрудничество](LICENSING_AND_COLLABORATION.md)
