# Duck — експериментальна архітектура операційної системи x86-64

<!-- README_LANGUAGE_SWITCHER -->
**Мови:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Мапа проєктів: [єдиний каталог проєктів Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

[English](README.md) · **Українська** · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Огляд проєкту

DAK об'єднує низькорівневу системну основу та користувацьке графічне середовище в одному OS-проєкті. Репозиторій містить C11-компоненти завантаження й ядра, контракти пам'яті та підсистем, нативні служби й драйвери, інтеграцію застосунків і desktop shell Mora.

## Один застосунок DAK

DAK — єдина операційна система з однією користувацькою оболонкою Mora. Усі 11 зовнішніх проєктів входять до одного репозиторію як вихідні модулі та відкриваються як робочі простори всередині Mora: Reaper, Pytyliki, OPlague, VentuSample, Kaskad, SAM, Potreby, DIND, Kungen, Noi та Builder-UPT. Це єдиний продукт, а не набір окремих настільних оболонок. Модулі зберігають власні ліцензії й межі виконання; імпортований код автоматично не збирається та не запускається.

## Основні напрями

- Метадані завантаження, інваріанти ядра та реєстрація підсистем.
- Бібліотеки C11 для керування пам'яттю, дескрипторів переривань і системних інтерфейсів.
- Нативний ABI, пакети, служби та інтеграція драйверів.
- Mora — спільна графічна оболонка й точка входу в застосунки.
- Застосунки та платформні компоненти всередині репозиторію ОС.

## Поточний стан розробки

DAK — кодова база операційної системи, що активно розвивається. Успішне збирання foundation-цілей через CMake не дорівнює повноцінному завантажуваному релізу ОС. Апаратну підтримку, служби ядра, графіку, драйвери та повний desktop stack слід оцінювати за окремим станом реалізації й інтеграції.

## Збирання нативної основи

Потрібні CMake 3.21 або новіший і компілятор C11.

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Ці команди збирають і тестують налаштовані нативні foundation-цілі; вони не означають створення повного інсталяційного образу ОС.

## Архітектура та дизайн

- [Дизайн-система Mora](MORA_DESIGN_SYSTEM.md)
- [Архітектура](ARCHITECTURE.md)
- [Ієрархія проєкту](project-hierarchy.v1.json)
- [Початок роботи](GETTING_STARTED.md)

## Участь і ліцензія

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
