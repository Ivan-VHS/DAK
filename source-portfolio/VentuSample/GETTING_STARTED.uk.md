# VentuSample — початок роботи

Перший запуск детермінованої офлайн-генерації аудіо.

## 1. Що робить VentuSample

VentuSample створює відтворювані лупи, чопи, біти та виробничі аудіоматеріали на основі явного seed, стильового профілю й обмежених параметрів. Портативне ядро поєднує DSP-компоненти на C11 та ядро на C++20. За наявності Qt 6 доступна нативна настільна робоча станція.

Документований аудіоконтракт — **офлайн-рендеринг**. Репозиторій не заявляє про наявність real-time DAW, запису в реальному часі, хоста VST/AU, хмарного сервісу або апаратного аудіодрайвера.

## 2. Вимоги

- CMake 3.21 або новіший.
- Компілятори C11 і C++20.
- Git.
- Qt 6 Widgets для додаткової настільної станції.

## 3. Збирання портативного ядра

Цей варіант не потребує Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## 4. Збирання Qt Workstation

За наявності Qt 6 Widgets:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

Якщо Qt не виявлено, портативне ядро все одно можна зібрати, але настільний виконуваний файл не буде створено.

## 5. Перша виробнича сесія

Виберіть seed, стильовий профіль та обмежені параметри. Для початку використайте один із профілів у examples/hip-hop-presets/:

- east-coast-pocket-93.json
- boom-bap-crate-88.json
- g-unit-knock-93.json
- golden-era-chop-90.json

Пресети — це набори параметрів, а не аудіозаписи чи сторонні sample packs. Зберігайте seed і версію пресета разом з експортованими файлами, щоб відтворити сесію.

Ядро підтримує обмежений вхід PCM16 WAV, нарізання на чотири фрагменти, транспонування зі зміною висоти тону за півтонами, офлайн-обробку, аналіз та експорт PCM16 WAV із pack manifest. Дотримуйтеся лімітів вхідних файлів із README.

## 6. Запуск настільного застосунку

Зберіть проєкт із VENTU_BUILD_DESKTOP=ON, а потім запустіть настільну ціль, створену вашою системою збирання. Пакет Windows доступний у [GitHub Releases](https://github.com/Ivan-VHS/VentuSample/releases).

## 7. Що читати далі

Див. [архітектуру](docs/ARCHITECTURE.md), [матрицю функцій](docs/FEATURES.md), [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md), [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) і [колекцію пресетів](examples/hip-hop-presets/README.md).

## Перший внесок

Зберігайте детермінізм рендерингу там, де його заявлено, обмежуйте розміри вхідних даних і параметри обробки, додавайте тести повторюваності. Не заявляйте про real-time або plugin-host функції без реалізованого й перевіреного шляху.
