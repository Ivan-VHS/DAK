# VentuSample

<p align="center"><strong>Детерминированное создание сэмплов и многодорожечное аудиопроизводство.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="docs/uiux/concept-board.svg" alt="Визуальная концепция VentuSample" width="100%"></p>
<p align="center"><sub>Концепт-превью продукта; актуальный статус реализации указан в документации репозитория.</sub></p>

## О проекте

VentuSample объединяет процедурный генератор сэмплов и аудиостанцию. Основной фокус — повторяемая офлайн-генерация аудио, многодорожечная аранжировка, маршрутизация и экспорт.

## Возможности

- Генерация сэмплов по ограниченным параметрам и сохранённым seed.
- Работа с WAV-клипами, дублями, дорожками, шинами и send-маршрутами.
- Сведение и экспорт PCM16 WAV через офлайн-рендеринг.
- Контроль уровней и работа с поддерживаемыми аудиовходами/выходами.

## Сборка и тесты

Профиль portable CMake собирает ядро без настольной рабочей станции:

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

## Статус

Qt Workstation собирается отдельным desktop-профилем. Опциональный VST3-хостинг зависит от официального SDK Steinberg. Аудиопроизводство и DSP остаются зоной ответственности VentuSample.

**Подробнее:** [Документация](docs/) · [Визуальный атлас](docs/visual-atlas/IDENTITY.md) · [Релизы](https://github.com/Ivan-VHS/VentuSample/releases) · [Лицензия](LICENSE)
