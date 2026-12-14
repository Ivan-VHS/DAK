# DAK — System Control Center

**Главное приложение-навигатор:** `control-center/index.html`

Центр показывает границы между boot path, kernel, DABI64, сервисами, desktop shell и host-side поверхностями. Host desktop и browser shell не выдаются за завершённую native OS session.

## Запуск

Из корня репозитория: `python -m http.server 8080 --directory control-center`

Откройте `http://localhost:8080`.

## Проверка

`python control-center/validate.py`

## Главное приложение

**Mora Desktop Shell** — `desktop/index.html`

Главная host-side оболочка и навигация приложений; не доказывает готовность native kernel desktop session.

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
