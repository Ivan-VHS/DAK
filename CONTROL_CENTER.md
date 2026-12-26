# System Control Center

**Основное приложение-навигатор:** Mora Native Desktop → кнопка **SYSTEM CONTROL**.

Control Center теперь доступен в нативном Qt 6 Widgets-приложении. Он загружает существующий `control-center/catalog.json`, показывает слои и статусы компонентов, поддерживает поиск и открывает локальные элементы только после C11-проверки пути и canonical-path containment. WebView и локальный HTTP-сервер для desktop-сценария не используются.

## Сборка и запуск нативного Control Center

Требуются CMake 3.21+, C11/C++20 compiler и Qt 6.4 Widgets:

```sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target duckos-desktop dak-repository-path-policy-tests --parallel
ctest --test-dir build/dak-desktop-native --output-on-failure -R "native-repository-path-policy|native-desktop-control-center-smoke"
```

Запусти `build/dak-desktop-native/duckos-desktop` (на Windows — бинарник в соответствующей конфигурационной папке), затем нажми **SYSTEM CONTROL**. Offscreen smoke запускается командой:

```sh
build/dak-desktop-native/duckos-desktop --control-center-smoke-test --root .
```

## Необязательный HTML preview

`control-center/index.html` оставлен как независимая browser-страница и визуальная справка. Он больше не является обязательной desktop-средой:

```sh
python -m http.server 8080 --directory control-center
```

Открой `http://localhost:8080`.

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
