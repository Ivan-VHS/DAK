# Potreby

<p align="center"><strong>Нативний прототип тактичного файтингу зі складом із 29 бійців.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="in_game_character_archive.png" alt="Прев’ю внутрішнього архіву персонажів Potreby" width="100%"></p>

## Про проєкт

Potreby — файтинг на C++20/X11 для Linux x86_64. Актуальна продуктова ціль — нативна гра в 02-Current-Source/v0.4.0; історичні прототипи та інтеграційні матеріали залишаються окремими шарами.

## Можливості

- 29 іменованих бійців і нативні Character Archive / Atlas Library.
- Версіоновані бойові дані, маніфести спрайтів і перевірка ресурсів.
- Контракт бойової симуляції з частотою 60 Гц.
- Відтворюваний Linux-пакет і перевірки якості релізу.

## Збірка й тести

Потрібні CMake 3.20+, компілятор C++20, заголовки розробки X11 і libpng, а також Python 3.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

## Статус

Прозорий атлас із 15 комірок бойових поз відповідає 15 доданим бійцям; для перших 14 використовуються портретний атлас і векторний fallback. Atlas Library показує джерела арту та контракти motion clips, але не всі анімаційні кліпи вже створені. Зображення вище — прев’ю архіву персонажів, а не твердження про повну готовність анімацій.

**Докладніше:** [Контракт анімації спрайтів](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [Склад бійців](02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json) · [Релізи](https://github.com/Ivan-VHS/Potreby/releases) · [Ліцензія](LICENSE)
