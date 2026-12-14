# DAK

![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проект входит в инженерный портфель с общей визуальной оболочкой; границы ядра, загрузки, нативной системы и MORA в DAK остаются определяющими. [Стандарт портфельного бренда](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Экспериментальная основа операционной системы x86_64 с отдельными desktop- и mobile-интерфейсами.**

DAK развивается как несколько самостоятельных инженерных слоёв: загрузочная основа ядра, нативные системные контракты, host-native MORA desktop, браузерная оболочка и мобильный PWA. Наличие оболочки не означает, что ядро уже предоставляет полноценную пользовательскую сессию.

[![CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)

## Слои системы

| Слой | Текущая область | Граница |
|---|---|---|
| x86_64 boot path | Limine handoff, Boot Info validation, раннее выделение кадров и serial diagnostics | Экспериментальная ранняя загрузка, без полноценной user session |
| Native contracts | Boot metadata, memory invariants, descriptor tables, event journal и C API | Проверенные библиотеки не равны готовым kernel services |
| MORA host desktop | Нативная Qt 6 desktop/workbench | Работает под host OS, а не как compositor ядра DAK |
| Browser desktop | Локальная web-оболочка и панели приложений | Не загружает ядро и не выполняет привилегированные операции |
| Mobile shell | Touch-first PWA в mobile-dak/ | PWA, не native mobile OS и не Android ROM |
| Reaper policy | Версионированные reference contracts системных политик | Reference runtime не является native kernel enforcement |

## Запуск браузерного desktop

Требуется Python 3. В корне репозитория:

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

Откройте [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/). Остановка сервера — Ctrl+C.

Дополнительный локальный newsroom service запускается отдельно:

~~~sh
PYTHONPATH=native/services python -m duckos_services news serve
~~~

Он использует RSS/Atom feeds и локальный cache. Без сервиса desktop остаётся доступен и не должен подменять отсутствующие новости выдуманными записями.

## Запуск мобильного PWA

~~~sh
python -m http.server 8000
~~~

Откройте http://localhost:8000/mobile-dak/ на телефоне или компьютере. Для установки service worker требуется HTTPS или localhost. Используйте действие браузера Add to Home Screen.

PWA содержит сенсорную навигацию, поиск приложений, локальные настройки внешнего вида, reduced-motion, web app manifest и offline cache статических ресурсов. Он не запускает процессы хоста.

## Сборка и тестирование

Browser shell (Node.js 18+):

~~~sh
npm test
~~~

Экспериментальные native kernel и service targets (Clang, LLD, Python 3, Make):

~~~sh
make -C native kernel initramfs test
~~~

Root native contract libraries (CMake 3.21+ и C11 compiler):

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Host-native Qt desktop собирается отдельно от ядра. Требования Qt и платформенные детали приведены в desktop build documentation.

## Статус ядра

Ранний boot path проверяет boot information, инициализирует ранние структуры, выполняет реализованную часть работы с памятью, выводит диагностику и останавливается. Он пока не запускает полноценную user-space session.

Process isolation, полноценный scheduler, syscall execution, полный lifecycle virtual memory и page tables, VFS, filesystem drivers, device enumeration, native networking, general driver loading и полный graphics stack не должны считаться реализованными kernel-возможностями без соответствующих тестов и записи в implementation status.

## Карта репозитория

| Путь | Назначение |
|---|---|
| kernel/ | Исходники раннего ядра и boot path |
| foundation/ | Boot metadata и низкоуровневые контракты |
| native/ | Native kernel, initramfs, services и utilities |
| desktop/ | Браузерный reference desktop |
| desktop-native/ | Host-native Qt desktop |
| mobile-dak/ | Mobile PWA и integration scaffolding |
| projects/ | Интегрированные исходники проектов |
| docs/ | Архитектура, статус реализации и release records |

## Документация и лицензирование

- [Архитектура](docs/ARCHITECTURE.md)
- [Архитектура ядра](docs/DAK_KERNEL_ARCHITECTURE_V2.md)
- [Статус реализации](docs/IMPLEMENTATION_STATUS.md)
- [План реализации](docs/IMPLEMENTATION_ROADMAP.md)
- [Руководство по boot image](docs/BOOTABLE_IMAGE.md)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Mobile shell](mobile-dak/README.md)
- [Native platform](native/README.md)
- [Участие](CONTRIBUTING.md) · [Безопасность](SECURITY.md)

Статус лицензирования DAK и notices сторонних компонентов приведены в [docs/LICENSING_STATUS.md](docs/LICENSING_STATUS.md). Не предполагайте, что все встроенные компоненты имеют одинаковые условия распространения.

## Материалы для новых участников

- [Начало работы](GETTING_STARTED.ru.md)
- [Частые вопросы](FAQ.ru.md)
