# Интеграция Potreby в Duck / Mora

## Каталог приложения

- Workbench ID: `potreby`.
- Название: `Potreby`.
- Категория: `Games`.
- Project root: `projects/potreby`.
- Entry point: `projects/potreby/release/bin/potreby`.
- Working directory: `projects/potreby`.
- Launch kind: `process` через `QProcess`.

Запуск разрешён только по явному действию пользователя. Shell интерпретатор, elevated execution и установка драйверов не используются. Путь программы и рабочий каталог должны разрешаться строго внутри корня пакета Duck.

## Build handoff

```sh
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

CMake target помещает host binary в `projects/potreby/release/bin/potreby`, соответствующий launcher manifest.

## Runtime boundary

Native QProcess target сейчас запускает тактический C++/X11 прототип. Он не исполняет `.rpr` и не должен описываться как полноценный Reaper-driven runtime. Для интеграции Reaper потребуется безопасный, ограниченный host bridge; он не должен позволять manifest произвольно передавать shell-команды или исполнять внешние пути.
