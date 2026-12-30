# System Control Center

**Основное приложение-навигатор:** Mora Native Desktop → кнопка **SYSTEM CONTROL**.

Control Center встроен в нативную Mora / Blackline-оболочку. Его экран отображает DAK System Constellation: шесть системных слоёв, пять архитектурных переходов и восемь закреплённых рабочих репозиториев. Карта и портфель читаются из версионированных JSON-контрактов; нативный экран не использует WebView или локальный HTTP-сервер. `control-center/catalog.json` остаётся источником данных для независимого browser preview и проверки каталога.

## Сборка и запуск нативного Control Center

Требуются CMake 3.21+, C11/C++20 compiler и Qt 6.4 Widgets:

```sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target dak-desktop --parallel
ctest --test-dir build/dak-desktop-native --output-on-failure -R "native-desktop-smoke|native-desktop-catalog"
```

Запусти `build/dak-desktop-native/dak-desktop` (на Windows — бинарник в соответствующей конфигурационной папке), затем открой **ЦЕНТР УПРАВЛЕНИЯ**. Offscreen smoke запускается командой:

```sh
build/dak-desktop-native/dak-desktop --smoke-test --root .
```

## Необязательный HTML preview

`control-center/index.html` оставлен как независимая browser-страница и визуальная справка. Он больше не является обязательной desktop-средой:

```sh
python -m http.server 8080 --directory control-center
```

Открой `http://localhost:8080`.

## System Atlas — единая карта интеграции

`control-center/system-atlas.html` — read-only companion view для четырёх существующих реестров: source portfolio v4, integration graph v1, локальных Mora workbenches и external workbench references. Он показывает архитектурную линию, восемь исходных проектов, интерфейсные контракты, зрелость связей и расхождения закреплённых commit. Не запускает проекты и не выдаёт registry-запись за доказательство рабочего runtime.

Запуск из корня репозитория:

```sh
python -m http.server 8080 --directory .
```

Открой `http://localhost:8080/control-center/system-atlas.html`. Проверка контракта:

```sh
node --test tests/system-atlas.test.mjs
```

Схемы и ограничения описаны в `docs/DAK_SYSTEM_ATLAS_V1.md`. System Atlas — снимок реестров, а не live telemetry или отдельный kernel service. Нативное Qt-окно Control Center остаётся основным desktop entry point.

## Главное приложение

**Mora Native Desktop** — `desktop-native/src/main.cpp`

Основная host-side оболочка Qt 6. Она работает под хостовой ОС и не выдаётся за kernel-launched DAK desktop session. Отдельное `desktop/demo/index.html` остаётся браузерной демонстрацией.

## Проверка каталога

`python control-center/validate.py`


## Слои проекта

### Системные приложения

- **Mora Workspace Capsule** — `desktop-native/src/workspace_capsule.cpp`: нативный переносимый профиль Mora; строгая проверка схемы, атомарный экспорт и подтверждаемый импорт локальных настроек.

- **Native Desktop Shell** — `native/desktop/shell/main.c`: Native shell entrypoint. [partial]
- **Native Compositor** — `native/desktop/compositor/main.c`: Экспериментальная compositor-поверхность. [partial]
- **Package Manager** — `native/pkg/duckpkg.py`: Локальные пакеты и пакетные операции. [partial]
- **Digital Necropolis** — `apps/digital-necropolis/manifest.v1.json`: Изолированная application manifest. [docs]
- **Mora Hardware Panel** — `mora/hardware/index.html`: Host-side панель аппаратной информации. [partial]

### Вспомогательные приложения

- **Live Image Builder** — `tools/build-live-image.sh`: Сборка системного образа. [tool]
- **Desktop Runner PowerShell** — `scripts/run-duck-desktop.ps1`: Host-side запуск разработки. [tool]
- **Desktop Runner Shell** — `scripts/run-duck-desktop.sh`: Host-side сценарий запуска. [tool]
- **Structure Check** — `scripts/verify_repository_structure.sh`: Проверка дерева репозитория. [tool]

### Системы и подсистемы

- **Boot Configuration** — `native/boot/limine.conf`: Конфигурация boot handoff. [partial]
- **Kernel Source** — `native/kernel/src`: Экспериментальная x86_64 основа ядра. [partial]
- **DABI64** — `src/abi/dabi64.c`: Нативный ABI-контракт. [partial]
- **Compatibility Layer** — `native/compat`: Ограниченная compatibility-среда. [partial]
- **Security Sandbox** — `native/security/duck-sandbox.py`: Host-side sandbox foundation. [partial]
- **User Services** — `native/services`: Системные сервисы и контракты. [partial]

### Фреймворки и системные контракты

- **Native Build** — `native/CMakeLists.txt`: Нативная сборка компонентов. [primary]
- **Full System Roadmap** — `.architecture/full-system-roadmap.v1.json`: Машиночитаемая карта развития. [docs]
- **Repository Layout** — `.architecture/repository-layout.v1.json`: Каноническая структура слоёв. [docs]
- **Compatibility Build** — `native/compat/CMakeLists.txt`: Сборка compatibility-компонента. [partial]

### Графика и дизайн

- **Mora Theme** — `desktop/styles.css`: Визуальная тема desktop shell. [primary]
- **Mora UI / UX** — `desktop/uiux-v2.css`: Компонентный интерфейсный слой. [partial]
- **IVHS Color System** — `design-system/ivhs-color-system-v1.css`: Общие визуальные токены. [primary]
- **DAK Brand** — `assets/ivan-vhs-brand.svg`: Общий брендовый знак. [docs]

### Остальные программные слои

- **System Contracts** — `contracts`: Версионированные системные интерфейсы. [partial]
- **Ecosystem Layer** — `ecosystem`: Межрепозиторные интерфейсы. [partial]
- **Native Tests** — `native/tests`: Тесты системного фундамента. [partial]
- **CI Workflows** — `.github/workflows`: Сборка, аудит и conformance. [tool]

## Definition of done

Наличие пути в каталоге не означает полной реализации. Готовность подтверждается согласованными кодом, тестами, документацией, совместимостью и CI evidence. Host-приложения, прототипы и документационные контракты маркируются отдельно.

## System Constellation — единая карта композиции

На странице **ЦЕНТР УПРАВЛЕНИЯ** нативной Mora-оболочки теперь отображается **DAK System Constellation** — граф системных слоёв и связанный каталог рабочих репозиториев.

- Каноническая карта: `federation/system-constellation.v1.json`.
- Нативная поверхность: `desktop-native/src/system_constellation_panel.cpp`, подключена к `BlacklineShellWindow::buildControlPage()`.
- Системная цепочка: Boot / Platform → Kernel → DABI64 → User Services → Mora / Desktop → Apps / Manifests.
- Между слоями показаны контракты перехода: validated handoff, syscall boundary, versioned contracts, service lifecycle / IPC и manifest-driven surfaces.
- Внешний портфель берётся из `federation/repositories.v4.json`: восемь закреплённых upstream-репозиториев показываются отдельно от ядра и нативной цепочки.

Статусы — репозиторные оценки зрелости, а не телеметрия и не автоматическое доказательство готовности. Текущий Mora Native Desktop обозначен как host-side приложение. Включённый в портфель проект не становится частью ядра, автоматически собираемым пакетом или запущенным системным сервисом.

Кнопка **OPEN LOCAL SOURCE** открывает только существующий путь внутри канонического корня DAK после проверки containment. Кнопка **OPEN REPOSITORY** открывает закреплённый HTTPS-репозиторий GitHub. Код соседних проектов не загружается, не собирается и не исполняется из этого экрана.

Проверка карты, последовательности рёбер, путей, восьми upstream-записей, форматов commit ID и запрета автоматической сборки/запуска выполняется командой:

```sh
python control-center/validate.py
```

Нативная поверхность входит в стандартную сборку `desktop-native` и не требует WebView или локального HTTP-сервера.
