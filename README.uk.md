# DAK

![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкт є частиною інженерного портфеля зі спільною візуальною оболонкою; межі ядра, завантаження, нативної системи та MORA у DAK залишаються визначальними. [Стандарт бренду портфеля](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Експериментальна основа операційної системи x86_64 з окремими desktop- і mobile-інтерфейсами.**

DAK розвивається як кілька незалежних інженерних шарів: завантажувальна основа ядра, нативні системні контракти, host-native MORA desktop, браузерна оболонка та мобільний PWA. Наявність оболонки не означає, що ядро вже надає повноцінну користувацьку сесію.

[![CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)

## Шари системи

| Шар | Поточна область | Межа |
|---|---|---|
| x86_64 boot path | Limine handoff, Boot Info validation, раннє виділення кадрів і serial diagnostics | Експериментальне раннє завантаження, без повної user session |
| Native contracts | Boot metadata, memory invariants, descriptor tables, event journal і C API | Перевірені бібліотеки не дорівнюють готовим kernel services |
| MORA host desktop | Нативний Qt 6 desktop/workbench | Працює під host OS, а не як compositor ядра DAK |
| Browser desktop | Локальна web-оболонка та панелі застосунків | Не завантажує ядро й не виконує привілейовані операції |
| Mobile shell | Touch-first PWA у mobile-dak/ | PWA, не native mobile OS і не Android ROM |
| Reaper policy | Версіоновані reference contracts системних політик | Reference runtime не є native kernel enforcement |

## Запуск браузерного desktop

Потрібен Python 3. У корені репозиторію:

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

Відкрийте [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/). Зупинити сервер можна через Ctrl+C.

Додатковий локальний newsroom service запускається окремо:

~~~sh
PYTHONPATH=native/services python -m duckos_services news serve
~~~

Він читає RSS/Atom feeds і використовує локальний cache. Без сервісу desktop залишається доступним і не повинен підставляти вигадані новини.

## Запуск мобільного PWA

~~~sh
python -m http.server 8000
~~~

Відкрийте http://localhost:8000/mobile-dak/ на телефоні або комп’ютері. Для встановлення service worker потрібен HTTPS або localhost. Використайте дію браузера Add to Home Screen.

PWA має сенсорну навігацію, пошук застосунків, локальні налаштування вигляду, reduced-motion, web app manifest та offline cache статичних ресурсів. Він не запускає процеси хоста.

## Збирання та тестування

Browser shell (Node.js 18+):

~~~sh
npm test
~~~

Експериментальні native kernel і service targets (Clang, LLD, Python 3, Make):

~~~sh
make -C native kernel initramfs test
~~~

Root native contract libraries (CMake 3.21+ і C11 compiler):

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Host-native Qt desktop збирається окремо від ядра. Вимоги Qt та платформні деталі наведені в документації desktop build.

## Стан ядра

Ранній boot path перевіряє boot information, ініціалізує ранні структури, виконує реалізовану частину роботи з пам’яттю, виводить діагностику й зупиняється. Він ще не запускає повноцінну user-space session.

Process isolation, повноцінний scheduler, syscall execution, повний lifecycle virtual memory і page tables, VFS, filesystem drivers, device enumeration, native networking, general driver loading і повний graphics stack не можна вважати реалізованими можливостями ядра без відповідних тестів та запису в implementation status.

## Карта репозиторію

| Шлях | Призначення |
|---|---|
| kernel/ | Вихідний код раннього ядра та boot path |
| foundation/ | Boot metadata і низькорівневі контракти |
| native/ | Native kernel, initramfs, services і utilities |
| desktop/ | Браузерний reference desktop |
| desktop-native/ | Host-native Qt desktop |
| mobile-dak/ | Mobile PWA та integration scaffolding |
| projects/ | Інтегровані вихідні коди проєктів |
| docs/ | Архітектура, статус реалізації та release records |

## Документація та ліцензування

- [Архітектура](docs/ARCHITECTURE.md)
- [Архітектура ядра](docs/DAK_KERNEL_ARCHITECTURE_V2.md)
- [Статус реалізації](docs/IMPLEMENTATION_STATUS.md)
- [План реалізації](docs/IMPLEMENTATION_ROADMAP.md)
- [Посібник із boot image](docs/BOOTABLE_IMAGE.md)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Mobile shell](mobile-dak/README.md)
- [Native platform](native/README.md)
- [Участь](CONTRIBUTING.md) · [Безпека](SECURITY.md)

Статус ліцензування DAK і notices сторонніх компонентів наведено в [docs/LICENSING_STATUS.md](docs/LICENSING_STATUS.md). Не припускайте, що всі вбудовані компоненти мають однакові умови поширення.

## Матеріали для нових учасників

- [Початок роботи](GETTING_STARTED.uk.md)
- [Поширені запитання](FAQ.uk.md)
