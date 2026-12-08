#  DAK — операционная система с приоритетом Reaper

<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan=VHS — DAK" width="100%"></p>

**Новая операционная система с нуля — слой за слоем, с проверяемой инженерией.**

DAK — проект операционной системы с Reaper в центре архитектуры. Он исследует, каким может стать целостное системное основание, если ядро, язык политик, рабочий стол и локальные инструменты развиваются как связанные части одной системы.

Проект объединяет загрузочную основу x86_64, эталонные контракты политик на Reaper и нативное desktop-приложение. Главный принцип — инженерная прозрачность: у каждого слоя есть ясная ответственность, каждая граница обозначена, а прототип никогда не выдаётся за готовую подсистему.

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="assets/readme/dakos-overview.svg" alt="DAK system architecture overview" width="100%"></p>

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Статус политик](policy/POLICY_STATUS.md) · [Зонирование репозитория](docs/REPOSITORY_ZONING.md) · [32 software types](docs/DAK_SOFTWARE_TAXONOMY_V1.md)

## Одна архитектура. Честное разделение стадий.

DAK — экспериментальная системная основа, а не готовая операционная система для повседневной работы. Текущий этап ядра ещё не предоставляет изоляцию процессов, планировщик, syscall ABI, файловую систему, загрузку драйверов, сеть или постоянную пользовательскую сессию. Desktop-приложение и браузерное демо существуют отдельно от загружаемого ядра. Это осознанный подход: архитектура растёт через проверяемые слои, а не через обещания, опережающие реализацию.

## Сборка нативного рабочего стола

**Требования:** CMake, инструментарий C++, Qt 6 Widgets и зависимости, перечисленные в документации сборки.

- Путь x86_64 Stage 1 проверяет передачу управления от Limine и Boot Info v1, выделяет ранний кадр 4 KiB, выводит DAK_BOOT_OK stage=1 и останавливается. QEMU-проверки BIOS и UEFI проходят.
- Reaper предоставляет эталонное направление policy-контрактов, включая 40 контрактов Core Subsystem MVP. Нативное enforcement ядром ещё не реализовано.
- У DAK есть нативное хост-приложение Qt 6 Widgets с окнами под управлением хостовой ОС и локальным каталогом приложений. Stage 1 kernel его не запускает.
- desktop/demo/index.html сохранён как браузерное reference preview. Это не нативный compositor и не desktop ядра.

**DAK пока не является повседневной операционной системой.** Host desktop, браузерная демоверсия и спецификации политик не должны выдаваться за возможности ядра. Актуальные свидетельства и незавершённая работа перечислены в [журнале реализации](docs/IMPLEMENTATION_STATUS.md).

## Сборка и проверка Stage 1

В Linux x86-64 установите CMake 3.21+, C11 toolchain, Make, binutils, curl, tar, xorriso и sha256sum. Preset исключает зависимости Qt desktop из сборки ядра.

```sh
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host --parallel 2
ctest --preset dak-stage1-tests
cmake --build --preset dak-stage1-iso --parallel 2
```

Для проверки загрузки BIOS и UEFI установите QEMU и OVMF:

```sh
boot/test-qemu.sh \
  --iso build/dak-stage1/DAK-Stage1-x86_64.iso \
  --ovmf-code /path/to/OVMF_CODE.fd \
  --ovmf-vars /path/to/OVMF_VARS.fd
```

Средство QEMU проверяет serial-маркеры BIOS и UEFI через OVMF. Без аргументов OVMF выполняется только BIOS-проверка. Детали см. в [руководстве по загрузке](docs/BOOTABLE_IMAGE.md). Статусы контрактов приведены в [реестре политик](policy/POLICY_STATUS.md).

## Сборка host desktop

Требуются CMake и C++ toolchain. Qt 6 Widgets необязателен: если компонент недоступен, CMake выводит сообщение `STATUS` и не регистрирует цель `dak_desktop_native`.

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

Desktop-цель необязательна и пропускается, если Qt 6 Widgets недоступен.

## Исследуйте DAK

[Документация системы](docs/README.md) · [DAK Desktop](docs/DAK_DESKTOP.md) · [Архитектура](docs/) · [Загрузочная основа](boot/README.md) · [Карта исходных компонентов](federation/repositories.v1.json)

[Браузерный эталон](desktop/demo/index.html) запускается локально. Он иллюстрирует концепции интерфейса, но не является композитором ядра.

## Принцип DAK

Сначала фундамент, потом эффектная оболочка. Политики отдельно от их исполнения. Desktop хоста отдельно от ядра. Каждая возможность должна подтверждаться явным контрактом и воспроизводимой проверкой.

**Можно запускать пользовательские приложения и драйверы?** В текущей стадии ядра — нет. Модель процессов, syscall, файловая система и службы драйверов остаются незавершённой работой.

## Участие

Перед изменениями прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). Сообщения о безопасности направляйте через [SECURITY.md](SECURITY.md). Сборочные зависимости и требования к host описаны в [DEPENDENCIES.md](DEPENDENCIES.md).

**Статус лицензии:** корневая лицензия проекта ещё не выбрана. Не считайте репозиторий разрешённым для внешнего распространения. См. [подробный статус](docs/LICENSING_STATUS.md).
