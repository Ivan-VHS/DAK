## Практическое руководство по реорганизации

Полная практическая редакция (38 706 символов): [REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md](REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md). Нормативным источником экосистемы остаётся [стандарт DAK](https://github.com/Ivan-VHS/DAK/blob/main/docs/REPOSITORY_STRUCTURE_STANDARD.md); этот документ — руководство по действиям и безопасной миграции.

# План реорганизации репозитория DAK
Дата инвентаризации: 18 декабря 2026 года
Нормативная основа: docs/REPOSITORY_STRUCTURE_STANDARD.md
Канонический профиль: docs/REPOSITORY_STRUCTURE_PROFILE.md
Машинная карта: .architecture/repository-layout.v1.json
Существующая проверка: scripts/verify_repository_structure.sh и .github/workflows/repository-structure.yml

## 1. Текущий снимок

Recursive Git tree содержит 3 338 записей. Основные области по числу записей: projects/ (1 452), docs/ (328), policy/ (178), tests/ (149), native/ (139), tools/ (82), kernel/ (80), mobile-dak/ (73), ecosystem/ (62), а также boot/, apps/, foundation/, desktop-native/, desktop/, duckboot/, federation/, schemas/, manifests/, security/ и другие.

Репозиторий уже имеет нормативный стандарт для всей экосистемы, профиль с таблицей канонических путей, machine-readable layout map, .github/CODEOWNERS, .gitignore, .gitattributes, .editorconfig и CI-валидатор. Поэтому этот план не создаёт вторую копию стандарта, не дублирует профиль и не добавляет параллельный workflow проверки структуры.

## 2. Цель реорганизации

Сохранить предметные границы ОС, ядра, загрузки, desktop shell, runtime, приложений, интеграций и подчинённых проектов. Навести порядок не через массовое перемещение верхнеуровневых каталогов, а через улучшение внутренней карты крупнейших доменов, прежде всего projects/, и проверку соответствия реальных путей машинной карте.

## 3. Приоритет №1 — каталог projects/

Каталог содержит 1 452 записи дерева и является главным кандидатом на доменную инвентаризацию. До любого перемещения:
1. Получить полное дерево projects/ на уровне 2–4.
2. Составить реестр подчинённых проектов и точек входа.
3. Разделить каждый элемент по типу: самостоятельный проект/submodule, интеграционный контракт, продуктовый модуль, документация, ресурс, generated artifact.
4. Сопоставить с .gitmodules, federation/, project manifests, CMake, package.json и workflow references.
5. Зафиксировать владельца, статус, входные точки и допустимые зависимости.
6. Не объединять независимые проекты и не менять их репозитории ради внутренней косметики DAK.

Если внутри projects/ обнаружатся тесно связанные микроприложения с общим lifecycle, их внутреннюю консолидацию можно планировать поэтапно. Исходные Git-репозитории остаются самостоятельными, если их жизненный цикл и владение независимы.

## 4. Сохранить системные архитектурные границы

- kernel/ — freestanding kernel и архитектурные механизмы.
- boot/, duckboot/ и boot-related paths — загрузочная цепочка, образы и проверяемые контракты загрузки.
- foundation/ — базовые системные и ABI-контракты, которые не должны зависеть от UI.
- native/ и desktop-native/ — нативная реализация и графические/оконные границы; не смешивать host tools с target OS code.
- desktop/, mora/ и apps/ — пользовательская композиция, shell и приложения согласно текущему профилю.
- projects/, ecosystem/ и federation/ — независимые компоненты и межрепозиторные соглашения.
- policy/, schemas/, catalogs/ и manifests/ — нормативные и машинно-читаемые контракты; не перемещать файлы по расширению.
- tests/ и root-level Reaper contract suites — проверяемые спецификации и системные сценарии; уточнить канонические места, не теряя уже используемые пути.

Операционная система в документации и интерфейсах должна называться точно Duck. Имя репозитория DAK остаётся именем хранилища, не подменяет продуктовый бренд.

## 5. Волны действий

### Волна A — актуализировать профиль
Сверить docs/REPOSITORY_STRUCTURE_PROFILE.md с .architecture/repository-layout.v1.json, реальными tree paths и workflow validators. Отдельно проверить, что статусы не обещают реализованность только потому, что файл или схема существует.

### Волна B — аудит проектов
Выпустить дерево projects/ до 4 уровней, карту project/submodule graph и таблицу публичных точек входа. Отдельно проверить gitmodules, лицензии и upstream provenance.

### Волна C — сборка и контракты
Построить граф CMake targets, toolchain, build presets, host/native targets, Reaper DABI64 boundary, policy schemas и tests. Для каждого физического перемещения перечислить все consumers.

### Волна D — точечные миграции
Один домен на PR. Использовать git mv. Не смешивать перенос каталогов с изменением ядра, загрузчика, ABI или пользовательского поведения. Обновлять .architecture/repository-layout.v1.json, профиль, build graph, workflows, manifests, docs и tests синхронно.

### Волна E — доказательства
Запускать repository-structure validation, CMake configure/build, native/boot contracts, relevant Reaper tests, schema checks и clean-clone workflow. Для затронутой платформенной матрицы фиксировать реальные результаты, не заявлять проверку неподдерживаемой среды.

## 6. Таблица решений

| Область | Текущее действие | Условие изменения |
|---|---|---|
| docs/REPOSITORY_STRUCTURE_STANDARD.md | KEEP — единый нормативный стандарт экосистемы | Только отдельный versioned review |
| docs/REPOSITORY_STRUCTURE_PROFILE.md | KEEP — локальная карта путей DAK | Обновлять при каждом принятом path migration |
| .architecture/repository-layout.v1.json | KEEP — машинный layout contract | Синхронно со структурными изменениями и schema validation |
| projects/ | INVESTIGATE — приоритетный полный inventory | Разделение только после project graph и ownership map |
| kernel/, boot/, foundation/ | KEEP — разные системные границы | Перемещение только с ABI/build/test proof |
| policy/, schemas/, manifests/ | KEEP — контракты и данные с разной семантикой | Никакого переноса по расширению |
| tests/ и Reaper suites | KEEP/INVESTIGATE по каждому path | Сохранить discovery и conformance consumers |

## 7. Что фиксирует данный PR

Этот PR добавляет только docs/REORG_PLAN.md, связывающий существующий стандарт, профиль и layout validator с конкретной последовательностью дальнейшего аудита DAK. Он не добавляет дублирующий стандарт, профиль, скрипт или workflow.

## 8. Критерии приёмки

- [ ] Machine-readable layout и profile описывают одинаковые существующие канонические пути.
- [ ] projects/ имеет классификацию доменов, подчинённых проектов и их независимых границ.
- [ ] Все root manifests и Reaper suites имеют назначение и владельца.
- [ ] Ни один путь не удаляется без анализа references в CMake, Git submodules, package manifests, workflows, tests и docs.
- [ ] Любое перемещение выполняется отдельным PR через git mv.
- [ ] repository-structure validator, schema checks, сборка и чистый клон проходят после миграции.
- [ ] В документации используется точное название операционной системы Duck.

## 9. Граница текущего внедрения

В рамках этого PR существующие каталоги не перемещаются, не удаляются и не объединяются. Git-история не переписывается; несмерженные ветки не удаляются; protection rules не меняются. В main план не записывается до review и merge PR.
