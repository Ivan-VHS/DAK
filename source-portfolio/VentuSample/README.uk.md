# VentuSample

<p align="center"><strong>Детерміноване створення семплів і багатодоріжкове аудіовиробництво.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="docs/uiux/concept-board.svg" alt="Візуальна концепція VentuSample" width="100%"></p>
<p align="center"><sub>Концепт-прев’ю продукту; актуальний стан реалізації наведено в документації репозиторію.</sub></p>

## Про проєкт

VentuSample поєднує процедурний генератор семплів та аудіостанцію. Основний фокус — повторювана офлайн-генерація аудіо, багатодоріжкове аранжування, маршрутизація та експорт.

## Можливості

- Генерація семплів за обмеженими параметрами й збереженими seed.
- Робота з WAV-кліпами, дублями, доріжками, шинами та send-маршрутами.
- Зведення й експорт PCM16 WAV через офлайн-рендеринг.
- Контроль рівнів і робота з підтримуваними аудіовходами/виходами.

## Збірка й тести

Профіль portable CMake збирає ядро без настільної робочої станції:

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

## Статус

Qt Workstation збирається окремим desktop-профілем. Опційний VST3-хостинг залежить від офіційного SDK Steinberg. Аудіовиробництво та DSP залишаються зоною відповідальності VentuSample.

**Докладніше:** [Документація](docs/) · [Візуальний атлас](docs/visual-atlas/IDENTITY.md) · [Релізи](https://github.com/Ivan-VHS/VentuSample/releases) · [Ліцензія](LICENSE)
