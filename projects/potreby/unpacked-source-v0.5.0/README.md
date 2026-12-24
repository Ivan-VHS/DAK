# Potreby — нативная сборка 0.7.0

C++20/X11 host для DAK. Доступны Arcade Story на 22 аренах, локальный Versus, Training и Fighter Gallery.

## Состав

- 15 выбираемых основных бойцов.
- Ещё 15 профилей остаются архивными источниками боевых техник и не попадают в выбираемый ростер.
- Тактическая подготовка из восьми ячеек: Attack, Maneuver или Mobile Guard.
- Контекстно-адаптивный CPU, meter, фирменные приёмы, footwork, уклонение, mobile guard, контратаки, hitstop, slow motion, частицы и разрушение арены.
- 22 арены, включая 13 дополнительных этапов Final Ray Zone.
- Нативный рендерер собирает прозрачный PNG-атлас из 15 отдельных 64-кадровых SVG бойцов. Каждый слот получает собственный авторский idle-кадр; геометрической подмены нет.

## Сборка

```sh
cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel 2
ctest --test-dir build/potreby --output-on-failure
cmake --install build/potreby --prefix build/potreby-install
```

Команды бинарника:

```sh
build/potreby/bin/potreby --help
build/potreby/bin/potreby --version
build/potreby/bin/potreby --asset-audit
build/potreby/bin/potreby --self-test
```

Зависимости: CMake 3.20+, C++20, X11 и libpng. Выходные файлы остаются вне source tree.

## Граница интеграции

Нативный C++20 host, браузерный JavaScript host и Reaper/C17 core — разные реализации симуляции. Единый versioned adapter ещё не подключён. Нативный host подтверждён только для Linux/X11; online PvP и другие платформы не заявляются. Аудиомодулей в сборке нет.
