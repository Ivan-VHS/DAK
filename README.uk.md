# Duck — експериментальна архітектура операційної системи x86-64

<!-- README_LANGUAGE_SWITCHER -->
**Мови:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Мапа проєктів: [єдиний каталог проєктів Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкт є частиною інженерного портфеля зі спільною візуальною оболонкою; межі ядра, завантаження, нативної системи та MORA у DAK залишаються визначальними. [Стандарт бренду портфеля](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Експериментальна основа операційної системи x86_64 з окремими desktop- і mobile-інтерфейсами.**

**Нова операційна система з перших принципів — шар за шаром, із перевірюваною інженерією.**

DAK — експериментальний проєкт операційної системи для x86-64. Він розділяє чотири сфери, які не можна змішувати: нативну завантажувальну основу та ядро, контракти політик Reaper, застосунки хостової ОС і відтворюваний екосистемний payload. Поточний образ демонструє перевірене завантаження Stage 1, а не повноцінну настільну операційну систему.

[Архітектура](docs/ARCHITECTURE.md) · [Архітектура ядра](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Статус реалізації](docs/IMPLEMENTATION_STATUS.md) · [Завантажувальний образ](docs/BOOTABLE_IMAGE.md) · [Дорожня карта](docs/IMPLEMENTATION_ROADMAP.md) · [Покажчик документації](docs/README.md)

![Огляд архітектури DAK](assets/readme/dak-overview.svg)

## Система коротко

- **Основа ядра:** Stage 1 для x86-64 на базі Limine перевіряє передачу керування від firmware та Boot Info v1, ініціалізує ранній шлях фізичних кадрів, виділяє й очищує кадр 4 КіБ, виводить `DAK_BOOT_OK stage=1` і зупиняється.
- **Нативний реєстр можливостей:** реалізація C11 забезпечує прив’язані до поколінь дозволи ресурсів, делегування з обмеженням прав, резервування квот, захист від повторних запитів, відкликання піддерева й інвалідацію епохи. Це реалізована підсистема, але не доказ готовності процесів, syscall чи керування пристроями.
- **Політики Reaper:** детерміновані довідкові контракти описують запуск, пам’ять, планування, обмежений IPC, capabilities, життєвий цикл сервісів та додаткові політики ядра. Успіх reference-політики не означає нативного виконання ядром.
- **Робочий стіл Mora:** нативний host-застосунок на Qt 6 Widgets створює вікна, якими керує хостова ОС. Це не kernel compositor, не оболонка під керуванням ядра й не сесія, яку запускає поточне ядро Stage 1.
- **Апаратні адаптери хоста:** необов’язкові нативні компоненти хостового середовища охоплюють телеметрію GPU у Windows, обмежене керування пристроями, введення з геймпадів, маршрутизацію WASAPI та окремі ONNX inference-провайдери. Вони працюють у застосунку хостової ОС, а не в режимі ядра.
- **Reference preview:** локальна браузерна демонстрація залишається засобом огляду UI. Це не нативний compositor; браузерний код не виконує зовнішні команди.

## Архітектура та повноваження

| Шар | Відповідальність | Поточна межа |
|---|---|---|
| Boot і kernel | Передача керування firmware, перевірка Boot Info, раннє виділення фізичних кадрів, низькорівневий стан машини | Лише Stage 1; ядро зупиняється до user mode |
| Політики Reaper | Типізовані контракти, детерміновані рішення та conformance-набори | Reference runtime; без неявних привілейованих ефектів |
| Нативні host-сервіси | Інтеграція з хостовою ОС, вікна застосунків та необов’язкові апаратні адаптери | Працюють як застосунки хостової ОС, поза ядром |
| Ecosystem payload | Закріплені вихідні коди проєктів, документація, схеми, повідомлення та host-інструменти | Дистрибутив вихідних кодів та інструментів, а не бінарники ядра |

Ядро задумане як єдиний власник апаратно видимого стану системи. Рішення policy саме по собі не є дозволом: допуск, резервування ресурсів, нативний ефект і свідчення завершення мають залишатися окремими стадіями.

## Збирання та перевірка

**Базові вимоги:** Linux x86-64 для ISO, CMake 3.21+, GCC/binutils та інструменти, перелічені в boot-скриптах. Для віртуального завантаження потрібен QEMU; для UEFI-перевірки додатково потрібні образи OVMF. Qt 6 Widgets необов’язковий для host-native Mora.

Збирання нативних C11-контрактів і тестів:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Збирання Stage 1 ISO:

```sh
bash boot/build-iso.sh --work-dir build/dak-boot --output build/DAK-Stage1-x86_64.iso
```

BIOS/UEFI smoke test QEMU (для UEFI вкажіть шляхи OVMF):

```sh
bash boot/test-qemu.sh --iso build/DAK-Stage1-x86_64.iso
```

Збирання екосистемного preview-образу:

```sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
```

Точні аргументи кожного скрипту доступні через `--help`; див. [завантажувальні інструменти](boot/README.md) та [свідчення bootable image](docs/BOOTABLE_IMAGE.md). Сам факт збирання ISO не доводить успішне завантаження — має пройти відповідний QEMU gate.

## Що ще не реалізовано

Поточне ядро Stage 1 не запускає процеси, supervisor служб, файлову систему, user mode, драйверний runtime або сесію Mora. Ще потрібно реалізувати чи кваліфікувати: повноцінне керування віртуальною пам’яттю та адресними просторами, модель процесів, syscall ABI, kernel-enforced перевірки capabilities, scheduler, timer/IRQ-маршрутизацію, ізоляцію пристроїв і драйверів, storage, network, графічний/аудіостек, інсталятор і desktop-сесію під керуванням ядра.

Контракти Reaper для installer, package manager, updates і driver runtime поки ухвалюють рішення рівня plan-only. Вони не записують диски, не встановлюють пакети, не завантажують драйвери, не змінюють firmware, не виконують DMA й не перемикають boot slots. Виконання на хості не є виконанням ядром.

Перша цільова архітектура — **x86-64 Intel/AMD**. Elbrus зберігається як сумісний напрям; це не означає наявності готового backend, завантажувального образу або фізичної матриці випробувань. Не заявляються Secure Boot, кваліфікація на фізичному обладнанні та повноцінна встановлювана desktop OS.

## Візуальна галерея Mora та екосистеми

**Поточні previews desktop і mobile:**

![Поточна desktop shell Duck](assets/screenshots/dak-desktop.png)

![Поточна mobile shell Duck](assets/screenshots/dak-mobile.png)

Старі браузерні screenshots нижче наведено лише як історичні reference; вони не описують поточне desktop-збирання.

У репозиторії є візуальні матеріали попередньої браузерної оболонки та чотирьох федеративних робочих середовищ. Зображення `dak-*.webp` нижче — **знімки попереднього браузерного preview**, а не інтерфейсу нової нативної оболонки Mora на Qt 6. Перевірений знімок поточної нативної Mora ще не додано до репозиторію, тому старий preview не видається за новий інтерфейс.

### Браузерний reference preview — попередня версія

![Попередній браузерний desktop preview DAK](assets/readme/dak-desktop.webp)

![Попередній preview launcher DAK](assets/readme/dak-launcher.webp)

![Попередній preview швидких налаштувань DAK](assets/readme/dak-quick-settings.webp)

![Попередній preview вікна застосунку DAK](assets/readme/dak-app-window.webp)

### Інтерфейси федеративних робочих середовищ

Це знімки застосунків суміжних проєктів, що працюють як інструменти хостової ОС; вони не є вікнами ядра чи свідченням наявності kernel-owned desktop session.

![Інтерфейс Reaper Studio](projects/reaper/assets/screenshots/reaper-studio.png)

![Інтерфейс робочої станції Pytyliki](projects/pytyliki/assets/screenshots/pytyliki-workstation.png)

![Інтерфейс робочого середовища OPlague](projects/oplague/assets/screenshots/oplague-workbench.png)

![Інтерфейс VentuSample Studio](projects/ventusample/assets/screenshots/ventusample-studio.png)

## Федерація екосистеми

Чотири суміжні проєкти закріплені точними Git-комітами в [маніфесті федерації](federation/repositories.v1.json). Вони зберігають незалежне володіння вихідним кодом, ліцензії та цикли випуску.

| Проєкт | Роль | Межа |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Системна мова та контракти політик | Нативний компілятор/backend і привілейоване виконання залишаються частковими |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Виявлення процесора, обмежені вимірювання та нативна інспекція | Host-workstation; апаратна інспекція лише для читання |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Свідчення про пристрої та драйвери | User-space інспекція; без встановлення чи виконання драйверів |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Процедурні семпли та офлайн-обробка аудіо | Host-side offline audio |

Закріплення версії вихідного коду не передає права власності. Під час розповсюдження зберігайте ліцензії та повідомлення кожного проєкту. Бінарники в release payload не є бінарниками ядра.

## Мапа проєкту

| Тема | Нормативний документ |
|---|---|
| Системна архітектура та відповідальність | [Архітектура](docs/ARCHITECTURE.md) |
| Інваріанти та межі ядра | [Архітектура ядра v2](docs/DAK_KERNEL_ARCHITECTURE_V2.md) |
| Свідчення поточної реалізації | [Статус реалізації](docs/IMPLEMENTATION_STATUS.md) |
| Збирання та QEMU-перевірка Stage 1 | [Завантажувальний образ](docs/BOOTABLE_IMAGE.md) · [Boot tooling](boot/README.md) |
| Політики Reaper та нативні служби | [Системні служби v1](docs/DAK_SYSTEM_SERVICES_V1.md) |
| Host-native desktop | [DAK Desktop](docs/DAK_DESKTOP.md) |
| Інтерфейси та модель desktop-об’єктів | [Контракт DABI64 desktop](docs/DABI64_DESKTOP_HOST_V1.md) |
| Закріплені інтеграції | [Manifest federation](federation/repositories.v1.json) |
| Математичні інваріанти | [Математичний покажчик](math/README.md) |
| Архітектурні рішення | [ADR](docs/adr/README.md) |

## Участь і юридичний статус

Перед зміною архітектури, входів збирання або інтерфейсів прочитайте [CONTRIBUTING.md](CONTRIBUTING.md), [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) та [DEPENDENCIES.md](DEPENDENCIES.md). Про вразливості повідомляйте згідно з [SECURITY.md](SECURITY.md).

**Статус ліцензії:** у корені DAK немає файлу `LICENSE` і загальної ліцензії проєкту. Публічна видимість не надає прав на розповсюдження. Федеративні проєкти зберігають власні ліцензії; не можна змінювати їхні умови або поширювати матеріали поза відповідними дозволами. Див. [статус ліцензування](docs/LICENSING_STATUS.md).

## Матеріали для нових учасників

- [Початок роботи](GETTING_STARTED.uk.md)
- [Поширені запитання](FAQ.uk.md)

## Повнота інженерної організації репозиторію
Карта приймання проєкту за шкалою 0→100: [профіль інженерної повноти](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md). Машинний контракт шляхів і workflow: [repository-completeness.v1.json](repository-completeness.v1.json). Перевірка запускається командою `python tools/verify_repository_completeness.py`.
