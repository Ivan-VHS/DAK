# VentuSample — начало работы

Первый запуск детерминированной офлайн-генерации аудио.

## 1. Что делает VentuSample

VentuSample создаёт воспроизводимые лупы, чопы, биты и производственные аудиоматериалы на основе явного seed, стилевого профиля и ограниченных параметров. Портативное ядро объединяет DSP-компоненты на C11 и ядро на C++20. При наличии Qt 6 доступна нативная настольная рабочая станция.

Документированный аудиоконтракт — **офлайн-рендеринг**. Репозиторий не заявляет о наличии real-time DAW, записи в реальном времени, хоста VST/AU, облачного сервиса или аппаратного аудиодрайвера.

## 2. Требования

- CMake 3.21 или новее.
- Компиляторы C11 и C++20.
- Git.
- Qt 6 Widgets для дополнительной настольной станции.

## 3. Сборка портативного ядра

Этот вариант не требует Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## 4. Сборка Qt Workstation

При наличии Qt 6 Widgets:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

Если Qt не обнаружен, портативное ядро всё равно можно собрать, но настольный исполняемый файл создан не будет.

## 5. Первая производственная сессия

Выберите seed, стилевой профиль и ограниченные параметры. Для старта используйте один из профилей в examples/hip-hop-presets/:

- east-coast-pocket-93.json
- boom-bap-crate-88.json
- g-unit-knock-93.json
- golden-era-chop-90.json

Пресеты — это наборы параметров, а не аудиозаписи или сторонние sample packs. Сохраняйте seed и версию пресета вместе с экспортированными файлами, чтобы воспроизвести сессию.

Ядро поддерживает ограниченный вход PCM16 WAV, нарезку на четыре среза, транспонирование с изменением высоты тона по полутонам, офлайн-обработку, анализ и экспорт PCM16 WAV с pack manifest. Соблюдайте лимиты входных файлов из README.

## 6. Запуск настольного приложения

Соберите проект с VENTU_BUILD_DESKTOP=ON, затем запустите настольную цель, созданную вашей системой сборки. Пакет Windows доступен в [GitHub Releases](https://github.com/Ivan-VHS/VentuSample/releases).

## 7. Что читать дальше

См. [архитектуру](docs/ARCHITECTURE.md), [матрицу функций](docs/FEATURES.md), [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md), [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) и [коллекцию пресетов](examples/hip-hop-presets/README.md).

## Первый вклад

Сохраняйте детерминизм рендеринга там, где он заявлен, ограничивайте размеры входных данных и параметры обработки, добавляйте тесты повторяемости. Не заявляйте о real-time или plugin-host функциях без реализованного и проверенного пути.
