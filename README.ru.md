<!-- DAK README · Русский · top-tier repository identity v1 -->
<!-- DAK / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="DAK editorial identity cover" width="100%" />
<h1>DAK — экспериментальная операционная система x86_64</h1>
<p><strong>Проверяемая основа ядра, нативные системные контракты и графическая оболочка Mora.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## Обзор

DAK — инженерный проект операционной системы, построенный вокруг экспериментального пути загрузки x86_64, основы ядра на C11, версионированных нативных интерфейсов, поэтапных служб пользовательского пространства, системных утилит и графической оболочки Mora. Этот репозиторий является каноническим деревом интеграции компонентов.

## Возможности системы

- Экспериментальная основа загрузки: проверка передачи управления Limine, состояния машины, карты памяти, раннего выделения кадров, основ подкачки и последовательной/кадровой диагностики.
- Версионированный DABI64 и интерфейсы загрузки, драйверов, служб, пакетов и возможностей.
- Три домена ответственности ядра: Platform Core, Execution & Trust Core и Device & I/O Fabric.
- Поэтапный запуск служб пользовательского пространства, надзор, IPC, телеметрия, восстановление и обновление.
- Графическая оболочка Mora на Qt 6 / C++20 с каталогом приложений, рабочими пространствами, панелями состояния и доком.
- Прикладной слой Reaper `.rpr` для системных политик, манифестов пакетов/образов, решений совместимости и межрепозиторных процессов.

## Архитектура загрузки и служб

```text
BIOS / UEFI → Limine → проверенная передача управления → ядро DAK → DABI64 → службы пользовательского пространства → Mora и приложения.
```

## Быстрый старт и проверка

Хостовые проверки используют npm, CMake 3.21+ и компилятор с поддержкой C11. Цели ядра без стандартной среды исполнения используют настроенный нативный инструментарий, включая Clang/LLD. Команды запускаются из корня репозитория.

```bash
npm test
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
make -C native kernel initramfs test services-test
make -C native compat-test
```

## Состояние реализации

Нативный путь загрузки — экспериментальная основа Stage 1. Успешная хостовая сборка или тест контракта не доказывает наличие полноценной загружаемой ОС с работоспособным графическим окружением. Зрелость ядра, пользовательского пространства и оболочки отслеживается отдельно; текущие подтверждения приведены в документе статуса реализации.

## Архитектурная ответственность

Ядро и платформенные адаптеры остаются нативными. Reaper отвечает за системные политики и оркестрацию служб пользовательского пространства через версионированные контракты DABI64 и нативные интерфейсы. Mora — графическая оболочка, а не замена проверенной реализации ядра или служб.

## Документация

- [Architecture](docs/ARCHITECTURE_2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Repository federation](docs/REPOSITORY_FEDERATION.md)
- [Three-core kernel map](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Sovereign integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## Хостовые и нативные проверки

Host tests and native freestanding targets are separate verification lanes. Passing one lane does not certify the others; retain the relevant build and test output with each implementation claim.

## Участие и лицензия

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). DAK maturity claims are limited to documented and tested implementation slices.</sub>

## Визуальная айдентика и доказательства

Обложка — типографический бренд-материал, а не скриншот запущенной сборки DAK. Существующие атласы и архитектурные изображения остаются концептами или системными схемами, пока не привязаны к снимку исполняемой сборки. Настоящий кадр рабочего стола должен указывать boot image или манифест сборки, коммит, профиль машины, графический бэкенд и сессию захвата. Успешная загрузка ядра, host-тесты и desktop-сессия — разные утверждения; их нельзя сводить к одному бейджу.

---

> 以稳固为基，以秩序为本。
