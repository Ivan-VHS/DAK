# План реорганизации репозитория OPlague
Дата инвентаризации: 18 декабря 2026 года
Основная ветка: main
Статус: базовая стандартизация и планирование миграций; существующие исходники не перемещались.

## 1. Текущая инвентаризация

Recursive Git tree содержит 816 записей, из них 55 отслеживаемых файлов непосредственно в корне. Существенные домены: docs/ (200 записей), tests/ (88), tools/ (80), crates/ (19), а также apps/, assets/, src/, oplag/, oplague/, ui/, schemas/ и integrations/. Есть Cargo.toml, rust-toolchain.toml, pyproject.toml и build.rs.

В корне находятся Python-файлы-кандидаты на классификацию: budget_planner.py, oplage_app.py, oplague_app.py, ui_motion.py, ui_theme.py и veelsevul_guard.py. Это не автоматически лишние файлы: каждый может быть точкой запуска, совместимым импортом, desktop entrypoint или участником packaging. Их нельзя переносить по одному расширению.

## 2. Целевая доменная модель

Сохранить одновременно существующие Rust crates и продуктовые домены. Уточнить границы:
- crates/ — самостоятельные Rust crates и их manifest/dependency contract;
- apps/ — пользовательские приложения и точки запуска;
- src/ — только код, который действительно принадлежит корневому package;
- oplag/ и oplague/ — проверить, отражают ли они разные продукты/слои или историческое дублирование;
- ui/ — UI-слой, не смешивать его с независимой бизнес-логикой;
- tools/ — инженерные утилиты;
- tests/ и fixtures — зеркалировать проверяемые публичные границы.

## 3. Приоритет №1 — root entrypoints

Для каждого из budget_planner.py, oplage_app.py, oplague_app.py, ui_motion.py, ui_theme.py и veelsevul_guard.py выполнить поиск импортов, launcher references, packaging metadata, workflow references и документационных ссылок. Назначить канонического владельца. Если внешний запуск зависит от текущего пути, перенести реализацию в домен только после добавления совместимого тонкого launcher-файла или синхронного изменения всех потребителей.

Результат этапа — таблица «старый путь → новый путь → потребители → тест», а не простое перемещение по типу .py.

## 4. Миграционный план

1. Снять граф Cargo.toml / rust-toolchain.toml / pyproject.toml / build.rs и workflow jobs.
2. Разделить root-entrypoints на KEEP, MOVE, REPLACE или INVESTIGATE.
3. Сопоставить crates ↔ apps ↔ src ↔ UI ↔ tests и определить циклические зависимости.
4. Один логический перенос на PR с использованием git mv.
5. Обновить imports, command entrypoints, Cargo targets, packaging, scripts, workflows, docs links и fixtures.
6. Запустить Rust/stack-specific checks, test suites и clean-clone build.
7. Зафиксировать миграционные заметки и оставить старые публичные entrypoints в роли compatibility shims на переходный период, если они нужны пользователям.

## 5. Что внедряется текущим PR

- docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md — общий стандарт организации дерева.
- docs/REORG_PLAN.md — индивидуальный план OPlague.
- scripts/repository-layout-audit.sh — read-only аудит tracked paths.
- .github/workflows/repository-layout-audit.yml — запуск аудита на pull_request и вручную.

Текущая волна не меняет существующие entrypoints, файлы реализации или каталоги. Существующие .gitignore, .gitattributes, .editorconfig, CODEOWNERS и другие workflow не перезаписываются.

## 6. Контроль готовности следующей волны

- [ ] Каждая корневая точка запуска классифицирована по потребителям.
- [ ] Cargo manifests и build.rs согласованы с целевыми путями.
- [ ] Нет неявных циклов между crates, apps, UI и src.
- [ ] Все изменённые imports и launchers покрыты тестами.
- [ ] CI workflows не ссылаются на старые пути.
- [ ] Clean clone повторяет сборку и инструкции README.
- [ ] PR разделяет простое перемещение и изменение поведения.

## 7. Граница текущего внедрения

Никакие файлы из main не удалены и не перемещены. Не переписывалась Git-история, не удалялись ветки и не менялись настройки защиты main. Любое физическое перемещение root-entrypoint требует следующего отдельного PR после завершения dependency audit.
