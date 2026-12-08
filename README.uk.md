#  Dak — операційна система з пріоритетом Reaper

<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS — DAK" width="100%"></p>

**Нова операційна система з перших принципів — шар за шаром, із перевірюваною інженерією.**

DAK — проєкт операційної системи, у центрі архітектури якого стоїть Reaper. Він досліджує, якою може стати цілісна системна основа, якщо ядро, мова політик, робочий стіл і локальні інструменти розвиваються як пов’язані частини однієї системи.

Проєкт поєднує завантажувальну основу x86_64, еталонні контракти політик на Reaper і нативний desktop-застосунок. Головний принцип — інженерна прозорість: кожен шар має чітку відповідальність, кожна межа позначена, а прототип ніколи не видається за готову підсистему.

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="assets/readme/dakos-overview.svg" alt="Dak system architecture overview" width="100%"></p>

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Статус політик](policy/POLICY_STATUS.md) · [Зонування репозиторію](docs/REPOSITORY_ZONING.md) · [32 software types](docs/DAK_SOFTWARE_TAXONOMY_V1.md)

## Одна архітектура. Чесне розділення етапів.

DAK — експериментальна системна основа, а не готова операційна система для щоденного використання. Поточний етап ядра ще не надає ізоляцію процесів, планувальник, syscall ABI, файлову систему, завантаження драйверів, мережу чи постійну користувацьку сесію. Desktop-застосунок і браузерне демо існують окремо від завантажуваного ядра. Це свідомий підхід: архітектура зростає через перевірювані шари, а не через обіцянки, що випереджають реалізацію.

Dak — експериментальний проєкт ОС із пріоритетом Reaper. Поточну роботу навмисно розділено на завантажувальну основу ядра, policy-контракти Reaper і нативний desktop-застосунок Mora для хостової ОС.

**Вимоги:** CMake, інструментарій C++, Qt 6 Widgets і залежності, наведені в документації збирання.

- Шлях x86_64 Stage 1 перевіряє передавання керування від Limine та Boot Info v1, виділяє ранній кадр 4 KiB, виводить DAK_BOOT_OK stage=1 і зупиняється. QEMU-перевірки BIOS та UEFI проходять.
- Reaper надає еталонний напрям policy-контрактів, зокрема 40 контрактів Core Subsystem MVP. Нативне enforcement ядром ще не реалізовано.
- Mora має нативний host-застосунок Qt 6 Widgets із вікнами під керуванням хостової ОС та локальним каталогом застосунків. Stage 1 kernel його не запускає.
- mora/index.html збережено як браузерне reference preview. Це не нативний compositor і не desktop ядра.

## Мапа системи

~~~mermaid
flowchart TB
  subgraph BOOT["x86_64 Stage 1 — QEMU verified"]
    L["Limine handoff"] --> B["Boot Info v1"]
    B --> F["Early 4 KiB frame"]
    F --> M["Serial marker / halt"]
  end
  subgraph POLICY["Reaper policy contracts"]
    R["Reference contracts"] --> T["Contract tests"]
    T -.-> N["Native enforcement pending"]
  end
  subgraph HOST["Mora host desktop — separate from kernel"]
    Q["Qt 6 Widgets"] --> W["Host-managed windows"]
    H["Browser reference preview"]
  end
  BOOT -.->|"desktop integration pending"| HOST
~~~

## Збирання нативної Mora

Збирання release-образу орієнтоване на Linux x86_64 і потребує Git із submodules, GCC/G++, CMake, Python 3 як інструмент збирання, Node.js 22, Qt 6 Widgets, xorriso, curl, tar, QEMU та OVMF.

~~~sh
cmake -S . -B build/mora-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --target dakos_mora_native --parallel
ctest --test-dir build/mora-native --output-on-failure
~~~

Ціль Qt Desktop необов’язкова й пропускається, якщо Qt 6 Widgets не знайдено. Mora працює як нативний застосунок хостової ОС і не запускається ядром Stage 1.

## Браузерне reference preview

Linux:
~~~sh
./scripts/run-mora.sh
npm test
~~~
Windows PowerShell:
~~~powershell
.\scripts\run-mora.ps1
npm test
~~~

Браузерна оболонка — демонстраційна поверхня. Вона не є нативним композитором і не означає інтеграції з ядром.

## Збирання release-образу

~~~sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/Dak-Release-x86_64.iso
~~~

Release-конвеєр перевіряє pins репозиторіїв, запускає збирання й тести проєктів, створює SHA-256 inventory та збирає гібридний BIOS/UEFI ISO. ISO — preview вихідного коду й інструментів, а не повноцінна встановлювана ОС.

## Стан ядра та наступні шари

| Layer | Status |
|---|---|
| Завантаження Stage 1 на x86-64 і перевірка Boot Info | Ізоляція та користувацькі процеси |
| Записи IDT для винятків 0–31 | Планувальник і syscall ABI |
| Початкове виділення фізичних кадрів по 4 КіБ | Повноцінні служби керування пам’яттю й таблицями сторінок |
| Перевірки завантаження QEMU BIOS/UEFI | Файлова система, завантаження драйверів і мережа |
| Host-native Qt desktop і довідкові контракти політики | Desktop-сеанс під керуванням ядра та готова ОС |

**DAK поки не є повсякденною операційною системою.** Host desktop, браузерна демоверсія та специфікації політик не мають видаватися за можливості ядра. Поточні свідчення й незавершену роботу наведено в [журналі реалізації](docs/IMPLEMENTATION_STATUS.md).

## Збирання та перевірка Stage 1

У Linux x86-64 встановіть CMake 3.21+, C11 toolchain, Make, binutils, curl, tar, xorriso та sha256sum. Preset не додає залежності Qt desktop до збирання ядра.

```sh
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host --parallel 2
ctest --preset dak-stage1-tests
cmake --build --preset dak-stage1-iso --parallel 2
```

Для перевірки завантаження BIOS та UEFI встановіть QEMU й OVMF:

```sh
boot/test-qemu.sh \
  --iso build/dak-stage1/DAK-Stage1-x86_64.iso \
  --ovmf-code /path/to/OVMF_CODE.fd \
  --ovmf-vars /path/to/OVMF_VARS.fd
```

Засіб QEMU перевіряє serial-маркери BIOS та UEFI через OVMF. Без аргументів OVMF запускається лише перевірка BIOS. Докладніше — у [посібнику із завантаження](docs/BOOTABLE_IMAGE.md). Статуси контрактів наведено в [реєстрі політик](policy/POLICY_STATUS.md).

## Збирання host desktop

Потрібні CMake і C++ toolchain. Qt 6 Widgets — необов’язковий компонент: якщо він недоступний, CMake виводить повідомлення `STATUS` і не реєструє ціль `dak_desktop_native`.

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

Desktop-ціль необов’язкова й пропускається, якщо Qt 6 Widgets недоступний.

## Досліджуйте DAK

[Документація системи](docs/README.md) · [DAK Desktop](docs/DAK_DESKTOP.md) · [Архітектура](docs/) · [Завантажувальна основа](boot/README.md) · [Карта вихідних компонентів](federation/repositories.v1.json)

[Браузерний еталон](desktop/demo/index.html) запускається локально. Він ілюструє концепції інтерфейсу, але не є композитором ядра.

## Принцип DAK

Спочатку фундамент, потім ефектна оболонка. Політики окремо від їх виконання. Desktop хоста окремо від ядра. Кожна можливість має підтверджуватися явним контрактом і відтворюваною перевіркою.

**Можна запускати користувацькі застосунки й драйвери?** На поточному етапі ядра — ні. Модель процесів, syscall, файлова система та служби драйверів залишаються незавершеною роботою.

## Участь

Перед змінами прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). Повідомлення про безпеку надсилайте через [SECURITY.md](SECURITY.md). Збиральні залежності й вимоги до host описані в [DEPENDENCIES.md](DEPENDENCIES.md).

**Статус ліцензії:** кореневу ліцензію проєкту ще не обрано. Не вважайте репозиторій дозволеним для зовнішнього поширення. Див. [детальний статус](docs/LICENSING_STATUS.md).
