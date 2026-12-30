# System Control Center

The native desktop **CONTROL** page now opens the same catalog as the **Mora System Map**. Its overview counts layers and catalogued components, while status filters separate primary, host-side, partial, documentation and tooling entries. These counts describe catalogue maturity only; they are not a live kernel-readiness score.

**Основное приложение-навигатор:** Mora Native Desktop → **CONTROL** → **OPEN MORA SYSTEM MAP**.

Control Center встроен в нативную Mora / Blackline-оболочку. Его экран отображает DAK System Constellation: шесть системных слоёв, пять архитектурных переходов и восемь закреплённых рабочих репозиториев. Карта и портфель читаются из версионированных JSON-контрактов; нативный экран не использует WebView или локальный HTTP-сервер. `control-center/catalog.json` остаётся источником данных для независимого browser preview и проверки каталога.

## Сборка и запуск нативного Control Center

Требуются CMake 3.21+, C11/C++20 compiler и Qt 6.4 Widgets:

```sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target dak-desktop dak-control-center-tests --parallel
ctest --test-dir build/dak-desktop-native --output-on-failure -R "native-control-center-maturity-filter|native-desktop-smoke"
```

Запусти `build/dak-desktop-native/duckos-desktop` (на Windows — бинарник в соответствующей конфигурационной папке), затем открой страницу **CONTROL** и выбери **OPEN MORA SYSTEM MAP**. Offscreen smoke запускается командой:

```sh
build/dak-native-desktop/dak-desktop --smoke-test --root .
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

## Единая архитектурная карта / System Atlas

Mora Native Desktop → **SYSTEM ATLAS** (в боковой панели и Dock; Ctrl+Shift+A). Страница нативная, работает без WebView и без сетевого запроса. Браузерное превью показывает тот же снимок рядом с каталогом.

Atlas объединяет четыре канонических источника: .architecture/module-boundaries.v1.json, .architecture/repository-systems.v1.json, .architecture/monolith-registry.v1.json и .architecture/monolith-binding.v1.json. Артефакт control-center/system-atlas.v1.json не редактируется вручную.

Пересборка и проверка:

~~~sh
python tools/build_system_atlas.py
python tools/build_system_atlas.py --check
python control-center/validate.py
python -m unittest discover -s tests -p "test_system_atlas.py" -v
~~~

Карта намеренно не выдаёт архитектурные декларации за живые метрики, CI, доказанный граф компоновки или runtime-интеграцию. Зрелость копируется из канонического реестра без повышения.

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

## Mora Nexus — единая карта проектов и модулей

В нативной оболочке Blackline/Mora добавлена страница **NEXUS / СВЯЗИ**. Она строит карту из ecosystem/nexus.v1.json: показывает владельца каждого проекта, назначение, межпроектные контракты и характер интеграции, а из карточки проекта открывает его GitHub-репозиторий.

Состояния связей намеренно различаются: integrated_adapter, optional, read_only, documented, host_adapter. Они обозначают границу интеграции, а не доступность процесса в данный момент. Страница не подменяет фактическую диагностику выдуманным online-статусом.

Проверка реестра и регрессионные тесты:

~~~sh
python tools/validate_nexus.py
python -m unittest discover -s tests -p test_nexus_manifest.py -v
~~~

Архитектура и правила добавления новых связей описаны в docs/MORA_NEXUS_FEDERATION_V1.md.
