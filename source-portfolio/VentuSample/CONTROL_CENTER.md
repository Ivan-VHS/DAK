# System Control Center

**Основное приложение-навигатор:** VentuSample Studio → **Вид и навигация → Открыть нативный Control Center…**

Каталог компонентов работает как отдельный Qt 6 Widgets-диалог внутри аудиостанции. Он использует существующий `control-center/catalog.json`, отображает слои, состояние и пути, поддерживает поиск и открывает GitHub/local entries с проверкой относительных путей. Ни WebView, ни локальный HTTP-сервер для desktop-сценария не нужны.

## Запуск нативного Control Center

Требуются CMake 3.21+, C11/C++20 и Qt 6 Widgets:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --target VentuSample ventusample_repository_path_policy_tests ventusample_control_center_tests --parallel 2
ctest --test-dir build --output-on-failure -R "ventusample-repository-path-policy|ventusample-native-control-center"
```

Запусти `build/VentuSample` (на Windows — `build/Release/VentuSample.exe`) и выбери **Вид и навигация → Открыть нативный Control Center…**. Каталог встраивается в Qt-ресурсы и доступен даже в portable-сборке без исходного checkout. В таком режиме локальное открытие файлов отключено, остаётся безопасная GitHub-навигация. Для локальной навигации по исходникам укажи корень checkout через `VENTUSAMPLE_ROOT`.

## Необязательный HTML preview

`control-center/index.html` сохранён как отдельная браузерная справка. Он не загружается в Qt-приложение и не является обязательной desktop-средой:

```sh
python -m http.server 8080 --directory control-center
```

Открой `http://localhost:8080`.

## Главное приложение

**VentuSample Studio** — `src/main.cpp`

Полноценная Qt 6 Widgets рабочая станция для офлайн-генерации, sample packs, sampler controls и DSP. Control Center остаётся read-only каталогом репозитория; он не запускает shell-команды, не устанавливает плагины и не меняет DSP/аудиофайлы.

## Слои проекта
### Системные приложения
- **Main Window** — `src/mainwindow.cpp`: Основное окно рабочей станции. [primary]
- **CineForge** — `src/cineforge_window.cpp`: Генерация и формирование sample packs. [partial]
- **Audio Suite** — `src/audio_suite.cpp`: Набор аудио-инструментов. [partial]

### Вспомогательные приложения
- **REAPER Track Health** — `integrations/cockos-reaper/Kora_Track_Health.lua`: Помощник диагностики дорожек. [tool]
- **REAPER Marker Report** — `integrations/cockos-reaper/Kora_Marker_Region_Report.lua`: Отчёт маркеров и регионов. [tool]
- **Project Quality** — `src/project_quality.cpp`: Проверки состояния проекта и сессии. [tool]

### Системы и подсистемы
- **Deterministic Generator** — `src/generator.cpp`: Генерация на основе seed и ограниченных параметров. [primary]
- **Native DSP Engine** — `src/native_dsp/block_engine.c`: Нативная обработка аудиоблоков. [primary]
- **Plugin Manager** — `src/plugin_manager.cpp`: Управление производственными плагинами. [partial]
- **Stochastic Routing** — `src/stochastic_routing.cpp`: Воспроизводимая маршрутизация эффектов. [partial]

### Фреймворки и контракты
- **CMake Build** — `CMakeLists.txt`: Корневая сборочная конфигурация. [primary]
- **Module Layer** — `modules`: Модульная структура проекта. [partial]
- **REAPER Audio Contract** — `integrations/reaper/audio_contract.rpr`: Контракт интеграции с Reaper. [docs]

### Графика и дизайн
- **IVHS Color System** — `design-system/ivhs-color-system-v1.css`: Общие цветовые токены. [primary]
- **Ivan-VHS Brand** — `assets/ivan-vhs-brand.svg`: Общий брендовый знак. [docs]
- **UI / UX Layer** — `src/ui_ux.cpp`: Реализация интерфейсного слоя. [partial]

### Остальные программные слои
- **Integrations** — `integrations`: REAPER и ecosystem adapters. [partial]
- **Native DSP** — `src/native_dsp`: Аудио processing слой. [partial]
- **Documentation** — `docs`: Архитектура и production boundaries. [docs]
- **CI Workflows** — `.github/workflows`: Repeatability, quality и сборка. [tool]

## Definition of done
Наличие пути в каталоге не означает полной реализации. Готовность подтверждается только согласованными кодом, тестами, документацией, совместимостью и CI evidence. Host-приложения, прототипы и документационные контракты маркируются отдельно.

Визуальная оболочка использует общий Ivan-VHS язык: чёрная основа, белая типографика, жёлтые сигналы, системные шрифты, адаптивная сетка и reduced-motion support.
