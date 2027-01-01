# Potreby

<p align="center"><strong>Нативный прототип тактического файтинга с ростером из 29 бойцов.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="in_game_character_archive.png" alt="Превью внутриигрового архива персонажей Potreby" width="100%"></p>

## О проекте

Potreby — файтинг на C++20/X11 для Linux x86_64. Актуальная продуктовая цель — нативная игра в 02-Current-Source/v0.4.0; исторические прототипы и интеграционные материалы остаются отдельными слоями.

## Возможности

- 29 именных бойцов и нативные Character Archive / Atlas Library.
- Версионированные боевые данные, манифесты спрайтов и проверка ресурсов.
- Контракт боевой симуляции с частотой 60 Гц.
- Воспроизводимый Linux-пакет и проверки качества релиза.

## Сборка и тесты

Нужны CMake 3.20+, компилятор C++20, заголовки разработки X11 и libpng, а также Python 3.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

## Статус

Прозрачный атлас из 15 ячеек боевых поз соответствует 15 добавленным бойцам; у первых 14 используются портретный атлас и векторный fallback. Atlas Library показывает источники арта и контракты motion clips, но не все анимационные клипы уже созданы. Изображение выше — превью архива персонажей, а не заявление о полной готовности анимаций.

**Подробнее:** [Контракт анимации спрайтов](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [Ростер бойцов](02-Current-Source/v0.4.0/assets/fighters/fighter_roster_30.json) · [Релизы](https://github.com/Ivan-VHS/Potreby/releases) · [Лицензия](LICENSE)
