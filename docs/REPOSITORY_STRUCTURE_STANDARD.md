# Единый стандарт организации дерева GitHub-репозитория

**Идентификатор:** IVAN-VHS-REPO-STRUCTURE-STD-001  
**Версия:** 2.0.0  
**Область действия:** инженерные, продуктовые и исследовательские репозитории Ivan-VHS.  
**Нормативные слова:** MUST — требование; MUST NOT — запрет; SHOULD — рекомендация; MAY — допустимый вариант.

## 1. Назначение

Дерево репозитория — это архитектурный интерфейс. По нему разработчик должен быстро понять, где находятся точка входа, реализация, публичные контракты, тесты, документация, сборка и инструменты. Грамотное дерево уменьшает время поиска, отделяет разные жизненные циклы и показывает границы ответственности.

Под «деревом» понимаются три структуры: **файловая** (каталоги и файлы), **ветвления** (main, рабочие ветки, PR и merge), **история** (коммиты, переименования, теги и релизы). Порядок достигается только согласованностью всех трёх.

Стандарт не требует одинаковой физической структуры у разных проектов. ОС, компилятор, аудиодвижок, научный корпус и документационный продукт не должны выглядеть одинаково. Они должны иметь единый принцип: **сначала описать реальную архитектуру, затем автоматизировать её защиту и только потом перемещать файлы**. Нельзя переносить модули ради визуального сходства с шаблоном.

## 2. Основные принципы

1. **Предсказуемость:** код, тесты, документы, контракты и сборка находятся по понятным именам.
2. **Одна ответственность — одно каноническое место:** не создавать конкурирующие копии реализации или спецификации.
3. **Границы важнее расширений:** группировать по домену, слою, ABI и жизненному циклу, а не просто по языку файла.
4. **Текущая архитектура важнее шаблона:** не добавлять искусственные src/core, lib, drivers, proofs или services, если такой реализации нет или у неё уже есть другой канонический путь.
5. **Реальное содержимое, не placeholders:** каталог появляется вместе с первым файлом и владельцем.
6. **История сохраняется:** перемещения выполняются через git mv или эквивалентную rename-aware операцию.
7. **Путь — часть интерфейса:** его используют code, build, tests, CI, docs, packaging и соседние репозитории.
8. **Статус подтверждается свидетельствами:** папка, схема или roadmap не доказывают готовую функцию.
9. **Проверки безопасны:** структурные validators read-only, детерминированы и не имеют побочных эффектов.
10. **Исключения объясняются:** отсутствие tests/, include/ или formal/ допустимо, если локальный профиль показывает эквивалент или причину.

## 3. Источники истины

При конфликте артефактов применять источник, который действительно подтверждает утверждение:

1. Исходный код определяет фактически реализованное поведение.
2. Тесты и CI показывают, что проверено, на какой ревизии, платформе и в каких пределах.
3. Versioned schema, API, ABI, grammar, protocol и manifest задают внешние и машинные контракты.
4. Build-файлы и release workflows определяют воспроизводимую сборку и поставку.
5. Документация объясняет поведение, ограничения, статус и владение, но не должна противоречить коду и тестам.
6. Roadmap, каталоги, mock-up и диаграммы описывают намерение, а не подтверждают реализацию.

Не повышать зрелость компонента из-за новой директории или записи в JSON. Если реализации или проверки нет, писать «запланировано», «частично» или «не проверено».

## 4. Логические слои

| Слой | Ответственность | Типичные места |
|---|---|---|
| Идентичность | Назначение, запуск, лицензия, вклад, безопасность | README, LICENSE, CONTRIBUTING, SECURITY |
| GitHub governance | CI, релизы, templates, владельцы | .github/workflows, CODEOWNERS |
| Документация | Архитектура, решения, статус, гайды | docs/, ADR, docs/README.md |
| Реализация | Продуктовый код, библиотеки, runtime | src/, native/, crates/, apps/, kernel/ |
| Контракты | API, ABI, схемы, протоколы | include/, schemas/, contracts/, policy/ |
| Верификация | Unit, integration, property, conformance | tests/, fixtures/, vectors/ или тесты в пакетах |
| Инструменты | Сборка, lint, генерация, аудит | tools/, scripts/, cmake/, automation/ |
| Материалы | Примеры, иллюстрации, данные, шаблоны | examples/, assets/, data/, templates/ |
| Происхождение | Источники, цитирование, эксперименты | CITATION.*, research/, formal/ при наличии checker |

Отсутствие необязательного слоя не является дефектом. Документационный репозиторий может не иметь src/, небольшая утилита — packages/. Большой компилятор не обязан сводить lexer, parser, IR, backend и runtime к универсальной папке src/core/.

## 5. Корень репозитория

В корне остаются README, правовые и инженерные документы, главные манифесты/build entry points, Git/editor-конфигурация и ограниченный набор доменных каталогов.

Для небольшого проекта 5–9 верхнеуровневых папок — хорошая отправная точка. Для ОС, компилятора, полиглотной системы, научного корпуса или модульного продукта каталогов может быть больше. Важнее, чтобы каждый корневой домен был перечислен в локальном профиле и имел ясную ответственность. Число папок само по себе не измеряет качество.

Не добавлять в корень случайные временные скрипты, экспорты, логи, дампы, IDE-конфиги, промежуточные бинарники и дубли документов. Корневой manifest допустим, если его использует сборка или tooling. Не подставлять случайную лицензию: при нерешённом юридическом статусе фиксировать статус, а не придумывать разрешения.

README — стартовая страница: назначение, подтверждённый статус и ограничения, требования, быстрый запуск, команды проверки, ссылка на архитектуру и карту дерева, CONTRIBUTING, SECURITY, релизы и лицензия. Длинные спецификации находятся в docs/ и в индексе, а не копируются в README.

## 6. Именование и вложенность

Для новых каталогов использовать единый lowercase стиль: kebab-case либо snake_case там, где этого требует язык. Не смешивать стили случайно. В путях исходников, build и CI не использовать пробелы и кириллицу. Не использовать misc, other, stuff, temp, backup, new или old как неограниченную свалку. Не добавлять parser-new, main-v2, final-final: версии отражаются в Git, tags и versioned contracts.

Переименование регистра на Windows выполнять через временное имя и два git mv. Для новых путей желательно не превышать 4–5 уровней, кроме осмысленных package namespaces, документационных и архитектурных иерархий. Не сокращать путь ценой смешивания обязанностей: modules/compiler/backend/target может быть оправдан, src/app/modules/core/internal/utils/common обычно означает неясное владение.

## 7. Шаблоны по типам проектов

### Приложение и сервис
Разделять точки запуска, доменную логику, адаптеры и общие библиотеки. В небольшом проекте допустима группировка по слоям; в растущем — по доменам, чтобы код, контракты и тесты одной функции находились рядом. Не вводить src/ только ради шаблона, если framework уже задаёт entry point.

### Нативный C/C++
Учитывать CMake/Make/MSBuild, public headers, private headers, platform adapters, target-specific code, fixtures и packaging. include/ содержит только реально публичные заголовки. Перенос исходника требует проверить target_sources, include directories, generated headers, test registration, install/export rules и IDE project files. Host utility нельзя путать с кодом целевого устройства.

### Rust workspace
crates/ содержит crate с собственными Cargo.toml, src/ и при необходимости tests/. Workspace manifest — единая точка композиции. Перемещение требует обновить workspace members, features, build.rs, lockfile и package metadata. Не держать две копии одного crate.

### Язык и компилятор
Различать спецификацию языка, lexer/parser, semantic model, IR, backend, runtime, stdlib, CLI, IDE, LSP/DAP и conformance tests. Документ языка не равен реализации; парсер не означает поддержку исполнения; ограниченный native backend не означает полную ABI/runtime parity. У каждой поверхности — собственные владельцы и доказательства.

### ОС и системная платформа
Разделять boot chain, kernel, architecture-specific code, runtime primitives, native services, apps, host tools, desktop shell, browser prototype, packaging и emulator/hardware evidence. Host-side скрипт не становится kernel-кодом из-за тематической близости. Mock-up и host shell не доказывают готовность kernel compositor. Отдельно фиксировать target architecture, ABI, linker layout, firmware inputs и QEMU/hardware tests.

### Аудио и мультимедиа
Разделять DSP engine, timebase, processing graph, GUI, compatibility adapters, creative assets, presets, schemas и export packs. Для аудио фиксировать формат, sample rate, channels, bit depth, происхождение и права. Детерминированный рендер учитывает seed, параметры и версию алгоритма. В VentuSample новые функции и инструменты остаются на нативном C++20/C11 стеке; Python не вводится как новый runtime или обходной путь.

### Исследовательский корпус
Различать определения, допущения, теорию, claims, доказательства, контрпримеры, конечные вычислительные проверки, эксперименты и приложения. Человеческое доказательство не равно machine-checked proof. formal/ нужен только при реальном proof assistant и воспроизводимой команде проверки. Библиография и происхождение источников обязательны для научных публикаций.

### Документационный продукт
Главными областями могут быть docs/, content/, data/, templates/ и tools/. Не создавать фиктивные src/ и tests/. Нужны индекс, link checks, Markdown lint, атрибуция изображений, build/publish workflow и отделение авторских материалов от фактов, исследований и черновиков.

### Полиглотный управляющий проект
Каноническая policy/specification хранится в одном месте; языковые adapters реализуют тот же контракт. Общие схемы и тестовые векторы версионируются. Remote side effects находятся за явной границей, имеют permission checks, idempotency и аудит.

## 8. Модульные границы

У крупного модуля должны быть: основная ответственность; публичная поверхность (API/header/schema/CLI); внутренние детали; разрешённые зависимости; тестовая стратегия; владелец; правила совместимости. Общие модули допустимы при реальном повторном использовании и одинаковой семантике. Не превращать shared/common/helpers в склад несвязанных функций.

Зависимости направляются в одну сторону: доменное ядро не знает о GUI, сети, shell, конкретной ОС или UI toolkit. Адаптеры реализуют интерфейсы верхнего уровня. Межрепозиторные интерфейсы фиксируются точной версией и conformance tests.

Несколько внутренних приложений можно объединить в modular monolith с одной точкой композиции и доменными модулями, но это не означает слияние самостоятельных GitHub-репозиториев. Независимый жизненный цикл, владельцы и release train — основания сохранить отдельный репозиторий.

## 9. Документация и решения

Каждый репозиторий MUST иметь docs/REPOSITORY_STRUCTURE_PROFILE.md. Он сопоставляет логические слои с фактическими путями, указывает исключения и не выдаёт planned directories за существующие.

Индекс документации (обычно docs/README.md) ведёт к архитектуре, установке/сборке, API/ABI и schemas, security/operations/release, модели тестирования, локальному профилю и ADR. Если docs/README.md уже существует — добавить ссылку туда, не создавать второй индекс.

Решения, меняющие доменные границы, зависимости, форматы, ABI, платформу или release lifecycle, записывать в ADR: контекст, решение, альтернативы, последствия и статус. Массовый перенос требует карты «до/после». Локализованные README обновлять с учётом parity workflow; не менять одну языковую копию, если проект требует синхронизации.

## 10. Контракты, тесты и данные

Каждый публичный schema/API/ABI/protocol/grammar/manifest имеет уникальное имя и версию, владельца, валидатор, положительные/отрицательные примеры и правила совместимости. Не хранить независимые копии одного контракта. Generated files имеют источник и команду генерации; их нельзя вручную редактировать, если они воспроизводимы из canonical input.

Тесты размещаются там, где ожидает build system: tests/, package tests, CTest, Rust crate tests, Go tests или vectors/. CI обязан обнаруживать их. По необходимости выделяются unit, integration, regression, property/fuzz, conformance, platform и end-to-end. Большие данные хранятся отдельно с checksum, лицензией и закреплённой версией.

Тест не должен незаметно обращаться к сети, личным файлам, production secrets или физическому устройству. Для numerical/audio tests фиксировать seed, платформу, компилятор, формат данных, допуски и метрики. Тест подтверждает только свой диапазон.

## 11. Git hygiene

### .gitignore
Исключать локальные зависимости, build, caches, IDE state, системные файлы, логи, временные файлы и секреты. Типичные шаблоны: node_modules, .venv/venv, __pycache__, .pytest_cache, .mypy_cache, .ruff_cache, .cache, build, dist, out, target, CMakeFiles, cmake-build-*, coverage, *.log, *.tmp, *.bak, .DS_Store, Thumbs.db, .idea и .vs. Список адаптировать к стеку, не скрывая реальные исходники. .env.example разрешён; реальные .env запрещены. .gitignore не удаляет уже tracked файл.

### .gitattributes
Зафиксировать text=auto, LF для обычного текста и CRLF для Windows batch/script, если требуется. Изображения, архивы, аудио, шрифты и бинарные артефакты обозначать binary. Крупные файлы рассматривать для Git LFS, Releases или артефактного хранилища.

### .editorconfig
Минимум: root=true, UTF-8, согласованный EOL, завершающий newline и удаление trailing whitespace. Отступы задавать по языку. Makefile требует табуляции. Не навязывать одну ширину отступов всем форматтерам.

Секреты нельзя коммитить даже в private repo. Secret scanning и push protection — дополнительная защита, не замена secret management. При утечке ключ сначала отзывают, затем оценивают историю и при необходимости очищают её.

## 12. GitHub governance и CI

.github/ содержит workflows, templates, CODEOWNERS и dependency-update config. Workflow имеет одно назначение. Повторяемые шаги выносятся в reusable workflow только при подтверждённом повторении.

Обязательные правила: минимальные permissions для GITHUB_TOKEN; закреплённые Actions версии; pinned toolchain там, где нужна воспроизводимость; разделение быстрых и платформенных проверок; отсутствие write permissions и секретов у untrusted PR-кода; публикация artifacts только из проверенной ревизии; понятные ошибки CI. Структурная проверка не имеет побочных эффектов.

CODEOWNERS сам по себе не включает обязательное review. Branch protection и rulesets — удалённые настройки GitHub; их нужно проверять в Settings, а не выводить из наличия файла.

Validator сверяет реальные пути с локальным профилем. Он не требует одинаковых каталогов у всех проектов и не блокирует весь исторический долг без baseline. Новые секреты/generated files могут быть hard-fail; старые исключения оформляются отдельным remediation plan.

## 13. Ветки, коммиты и релизы

По умолчанию GitHub Flow или trunk-based: main — проверяемая ветка; работа — в коротких feature/, fix/, docs/, refactor/, test/, chore/; изменения проходят PR/review/checks; после merge рабочая ветка удаляется; релиз фиксируется tag и release notes.

Примеры имён: docs/repository-map, refactor/native-adapter, fix/path-case, chore/structure-audit. Не использовать личные имена и долгоживущие ветки без причины. Перед удалением старую ветку сравнить с main и проверить уникальные commits.

Conventional Commits (feat, fix, docs, refactor, test, build, ci, chore, perf, revert) полезны при автоматизации changelog. Выбрать одну merge strategy: squash для самостоятельной задачи; merge commit для сохранения topology; rebase для линейной истории. Не сочетать linear history с повсеместными merge commits. Auto-delete branches включать, если это соответствует процессу.

SemVer применять к версионируемому продукту/API: MAJOR — несовместимость, MINOR — совместимая функция, PATCH — исправление. Исследовательские материалы и внутренние каталоги не обязаны имитировать стабильный пакет.

## 14. Безопасная реорганизация: пошаговый план

### Шаг 0. Снять baseline
Установить владельцев, default branch, открытые PR, release branches, submodules, внешних потребителей, workflow path filters и состояние сборки. Проверить чистое рабочее дерево и локальные изменения.

### Шаг 1. Backup и рабочая ветка

~~~sh
git status --short
git switch main
git pull --ff-only
git clone --mirror https://github.com/OWNER/REPO.git ../REPO-backup.git
git switch -c chore/reorganize-repository
~~~

Убедиться, что backup читается. Он не заменяет зафиксированный commit SHA baseline.

### Шаг 2. Снимок текущего дерева

~~~sh
git ls-files > /tmp/repository-files.txt
git ls-files | awk -F/ '{ if (NF > max) max = NF } END { print "max depth:", max }'
git ls-files | sed 's#/.*##' | sort -u
git status --short
~~~

Записать число tracked files, корневые элементы, глубокие пути, крупные blobs, дубли, generated files и реальные entry points. tree-утилита полезна, но не должна быть обязательной зависимостью аудита.

### Шаг 3. Карта «сейчас → целевой путь»

Заполнить таблицу до первого move:

| Сейчас | Целевой путь | Причина | Ссылки/потребители | Проверки | Решение |
|---|---|---|---|---|---|
| old/path | new/path | владелец и назначение | код/docs/CI/другие repo | build/test | оставить/перенести/удалить |

Последняя дата изменения не доказывает, что файл мёртвый. Перед удалением проверить consumers, релизы и внешние ссылки.

### Шаг 4. Исправить гигиену
Проверить .gitignore, .gitattributes, .editorconfig. Секреты отозвать до очистки истории. Не делать массовый git rm без списка и review. Не удалять third-party notices, лицензии и provenance.

### Шаг 5. Перемещать один домен за раз

~~~sh
git mv old/module.c src/module/module.c
git mv old/module.h include/project/module.h
git diff --cached --find-renames --summary
git log --follow -- src/module/module.c
~~~

Разделять commit перемещения и commit изменения содержимого. Не менять бизнес-логику в PR, который должен менять только расположение.

### Шаг 6. Обновить граф ссылок
Проверить imports/includes; CMake/Make/Cargo/package/pyproject/.csproj; generated inputs; test discovery и fixtures; workflow paths/cache/artifacts; Docker/installer/release scripts; README всех языков и docs indexes; CODEOWNERS; manifests; submodules; deployment и cross-repo contracts.

Поиск старого пути:

~~~sh
grep -RIn --exclude-dir=.git --exclude-dir=build "old/path" .
~~~

Совпадения в исторических примерах проверять вручную; не выполнять глобальную замену без анализа.

### Шаг 7. Проверить локально и на clean clone
Запустить formatter/linter, schema checks, unit/integration/conformance tests, сборку затронутых targets, link checks и package smoke tests. При платформенных изменениях проверить поддерживаемые ОС/архитектуры.

~~~sh
git clone https://github.com/OWNER/REPO.git /tmp/repo-clean-check
cd /tmp/repo-clean-check
~~~

Повторить команды README. Если сборка требует старого cache или незакоммиченного файла, миграция не завершена.

### Шаг 8. PR и проверка после merge
В PR включить карту до/после, обновлённые пути, результаты проверок и known gaps. Смотреть rename-aware diff. После merge проверить Actions, release artifacts, links и downstream consumers. Сохранить профиль и commit SHA.

## 15. История, большие файлы и секреты

Переписывание истории через git-filter-repo — крайняя мера, не косметическая операция: меняются commit IDs, возможны проблемы с signatures, PR refs и внешними ссылками. Для обычного перемещения достаточно git mv.

При утечке сначала отозвать/заменить токен и проверить его использование. Удаление файла из текущей ветки не делает старый ключ безопасным. Историю очищать по согласованному плану, с backup, force update и инструкцией повторного клонирования. Не позволять старым клонам вернуть загрязнённые объекты.

Большие binary assets хранить в Git LFS, Releases или артефактном хранилище после проверки лицензии, размера, provenance и consumers. Размер — сигнал для review, а не абсолютный запрет для аудио, научных и regression fixtures.

## 16. Структурные проверки и обслуживание

Validator MUST проверять объявленные в профиле обязательства: наличие нужных файлов и каталогов, документационного индекса, ссылки на профиль, плана реорганизации, самого validator и структурного workflow. Индекс MUST содержать ссылки и на локальный профиль, и на локальный план миграции. Он MUST быть read-only и выдавать понятные ошибки.

Структурный аудит SHOULD дополнительно печатать измеримые показатели: количество отслеживаемых файлов, количество элементов верхнего уровня и максимальную глубину пути. Количественные пороги используются как предупреждения, а не как универсальная оценка качества. Коллизии путей, отличающихся только регистром, SHOULD быть блокирующей ошибкой: такой tree может работать в Linux и ломаться на Windows/macOS.

В workflow для pull_request структурный аудит SHOULD checkout точный `github.event.pull_request.head.sha`, а для push/ручного запуска — `github.sha`. Для read-only проверки рекомендуется `persist-credentials: false`; токен не должен оставаться в рабочем каталоге, если последующие шаги не обращаются к GitHub API.

Разделять hard errors и warnings. Новые .env, ключи и generated files могут блокировать PR; старые исторические исключения фиксировать baseline/remediation issue, иначе unrelated PR будут постоянно падать.

Ежемесячно проверять открытые PR/ветки, красные и отключённые workflows, новые root dirs, generated files, секреты и крупные blobs. Ежеквартально пересматривать границы модулей, дубли, dead code, CODEOWNERS, cross-repo consumers и clean-clone build. Не дробить каталоги ради эстетики и не превращать их в свалку.

Новый каталог разрешён, если имеет отдельную ответственность, реальное содержимое, владельца, тестовую стратегию и запись в профиле. Удаление требует поиска потребителей. Объединение реализаций требует canonical implementation, parity tests и migration window. Compatibility обеспечивается явным shim с описанным сроком, а не вечной копией старой папки.

## 17. Критерии приёмки

**Файловое дерево**
- [ ] В корне только входные документы, manifests, Git-конфиги и описанные домены.
- [ ] Для каждого крупного домена понятны ответственность и canonical path.
- [ ] Нет дублей, временных копий и пустых placeholder directories.
- [ ] Индекс ведёт к архитектуре, статусу, руководствам и локальному профилю.
- [ ] Generated artifacts и секреты не добавляются в Git.
- [ ] Имена единообразны и работают на Windows/Linux.

**Границы и доказательства**
- [ ] Код, тесты, схемы и документы описывают одну архитектуру.
- [ ] Публичные и cross-repository интерфейсы имеют владельцев и версии.
- [ ] Статус функций подтверждён кодом/тестами либо явно обозначен планом.
- [ ] Историю перемещений можно проследить rename-aware diff.

**GitHub и релизы**
- [ ] Есть CI и структурная проверка с минимальными permissions.
- [ ] Untrusted PR code не получает write token/production secrets.
- [ ] main защищена правилами GitHub, если это утверждено политикой.
- [ ] Ветки короткоживущие, merge strategy описана, release tags воспроизводимы.

**Миграция**
- [ ] Есть backup и build baseline.
- [ ] Составлена карта «до/после».
- [ ] Ссылки обновлены в code/build/CI/packaging/docs/consumers.
- [ ] Проверки пройдены на чистом клоне.
- [ ] Структурный PR отделён от бизнес-логики.

## 18. Карта применения к репозиториям Ivan-VHS

Это описание текущих канонических областей, а не приказ немедленно их переименовать. Точная карта и исключения находятся в локальном профиле.

| Репозиторий | Канонические области | Контракты, проверки, документы | Основная осторожность |
|---|---|---|---|
| Pytyliki | src/, include/, cmake/, desktop/, modules/ | tests/, fixtures/, schemas/, contracts/, docs/ | C11, host GUI, ABI и measurement paths менять согласованно |
| Reaper | reaper/, language/, src/, include/, stdlib/, frameworks/, studio/ | tests/, schemas/, docs/ | Разделять язык, reference runtime, native backend и IDE |
| OPlague | oplague/, crates/, apps/, ui/, tools/ | tests/, schemas/, docs/, examples/ | Read-only inspection, Rust interop и desktop имеют разные границы |
| VentuSample | src/, modules/, CMake и desktop surfaces | tests/, schemas/, assets/, examples/, docs/ | Нативный C++20/C11 engine отдельно от assets, presets и pack metadata |
| DAK | kernel/, boot/, foundation/, runtime/, native/, apps/, desktop/, duckos/ | tests/, schemas/, manifests/, policy/, docs/ | ОС Duck: kernel/target code не смешивать с host desktop, browser и automation |
| Kaskad | src/kaskad_k3/, native/, formal/ при наличии checker | tests/vectors/, schemas/, CITATION.*, docs/01–08 | Разделять математические утверждения, доказательства и вычислительные тесты |
| Ynifed | src/, native/, language/, database/, desktop/, apps/ | tests/, docs/, contracts | Decision archive, YNI, data language и proof compiler имеют отдельное владение |
| MEMENTO | native/, rift/, apps/, integrations/ | tests/, docs/, versioned RIFT contracts | C11 API, host app и record contract не дублируют друг друга |
| SAM | policy/, contracts/, cmd/, src/, lua/, neuro/, sql/, scripts/ | docs/, workflows, conformance tests | Одна canonical policy, тестируемые adapters и один remote side-effect boundary |
| Kungen | docs/, data/, templates/, tools/, control-center/ | workflows, docs/reference, docs/method, docs/practice | Documentation-first repo; не создавать фиктивные src/ и tests/ |

## 19. Локальные профили и порядок внедрения

Каждый репозиторий MUST иметь локальный профиль, который точнее общей таблицы и является источником истины для конкретных путей:

- Pytyliki — docs/REPOSITORY_STRUCTURE_PROFILE.md и scripts/verify_repository_structure.sh.
- Reaper — docs/REPOSITORY_STRUCTURE_PROFILE.md и scripts/verify_repository_structure.sh.
- OPlague — docs/REPOSITORY_STRUCTURE_PROFILE.md и scripts/verify_repository_structure.sh.
- VentuSample — docs/REPOSITORY_STRUCTURE_PROFILE.md и scripts/verify_repository_structure.sh.
- DAK — docs/REPOSITORY_STRUCTURE_PROFILE.md, .architecture/repository-layout.v1.json и scripts/verify_repository_structure.sh.
- Kaskad — docs/REPOSITORY_STRUCTURE_PROFILE.md и scripts/verify-repository-structure.sh.
- Ynifed — docs/REPOSITORY_STRUCTURE_PROFILE.md и tools/verify_repository_structure.sh.
- MEMENTO — docs/REPOSITORY_STRUCTURE_PROFILE.md и tools/verify_repository_structure.sh.
- SAM — docs/REPOSITORY_STRUCTURE_PROFILE.md и tools/verify_repository_structure.sh.
- Kungen — docs/REPOSITORY_STRUCTURE_PROFILE.md и tools/verify_repository_structure.sh.

Практический порядок: snapshot дерева → сверка с профилем → список дублей/неясных путей → карта владельцев → проверка ссылок code/build/tests/docs/CI → отдельная ветка → перенос одного домена → clean-clone test → review PR. Удаление и переписывание истории не входят в автоматическую миграцию.

Общая норма поддерживается в DAK как единый стандарт, остальные репозитории принимают локальную адаптацию через собственные PR. Версия 2.0.0 не требует массового перемещения всех корневых каталогов: первыми результатами являются локальные профили, validators, workflow и проверяемая карта ответственности.