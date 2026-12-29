# План реорганизации репозитория VentuSample
Дата инвентаризации: 18 декабря 2026 года
Основная ветка: main
Статус: базовый стандарт и карта миграции; файлы продукта не перемещались.

## 1. Текущая инвентаризация

Recursive Git tree содержит 793 записи и 47 отслеживаемых файлов непосредственно в корне. Основные области: docs/ (185 записей), src/ (105), tests/ (82), tools/ (33), integrations/ (23), examples/ (41), .github/ (82), а также cmake/, modules/, assets/, automation/, vocabulary/, design-system/ и другие домены.

В репозитории уже есть .editorconfig, .gitattributes, .gitignore, CODEOWNERS и развитый workflow-набор. Существующий фундамент качества сохраняется, новые правила не должны заменять или дублировать действующие CI-политики без сравнения.

## 2. Целевая доменная модель

Сохранить существующие CMake entrypoints и построить явную карту ответственности:
- src/ — основная реализация продукта;
- modules/ — самостоятельные функциональные модули только при наличии реальных контрактов;
- integrations/ — адаптеры внешних форматов и программ;
- tools/ — инженерные инструменты и утилиты сопровождения;
- assets/ и vocabulary/ — ресурсы и словари с документированным форматом;
- tests/ — проверки ядра, интеграций, генерации и пользовательских сценариев;
- docs/ — архитектура, формат данных, сборка, пользовательские руководства и миграции.

Не создавать второй параллельный слой src/core или packages, если текущий CMake-граф уже определяет эти границы.

## 3. Особые требования технологического стека

VentuSample — нативный аудио-продукт. Новые функциональные части и вспомогательные средства реализации следует сохранять в принятом нативном стеке C++20/C11 и существующих средствах сборки. Не добавлять Python как runtime-реализацию новых функций. Python-файлы, если они уже применяются в проверках или вспомогательной инженерии, рассматривать отдельно и не удалять без оценки существующих workflow.

Аудио-ресурсы, семплы, waveforms, presets, модели и тестовые media fixtures необходимо разделять по назначению. Исходные ресурсы хранить только при необходимости и с ясной лицензией; generated audio, temporary renders и build caches не должны попадать в Git. При необходимости крупных неизменяемых исходных файлов оценить Git LFS, а release outputs публиковать как артефакты.

## 4. Приоритетные карты зависимостей

1. CMake targets ↔ src/ ↔ public/private headers ↔ modules/.
2. Generation/render pipeline ↔ audio formats ↔ assets/vocabulary.
3. UI/CLI ↔ application services ↔ core processing.
4. Integrations ↔ external host/software interfaces.
5. tests/fixtures ↔ DSP/generation/output validation.
6. GitHub workflows ↔ CMake presets, build scripts, packaging and release paths.

Для перемещения любого модуля сначала определить все include paths, resource lookup paths, CMake source lists, test fixtures, packaging references и workflows.

## 5. Поэтапная миграция

- Этап A: построить карту CMake targets и доменов без изменения исходников.
- Этап B: выявить дубликаты и тесно связанные части; для каждого кандидата сформировать таблицу KEEP/MOVE/MERGE/INVESTIGATE.
- Этап C: один домен на отдельный PR; использовать git mv и отделять перенос от изменения поведения.
- Этап D: обновить CMake, resource lookup, include paths, workflow scripts, docs и packaging.
- Этап E: запустить native build/test matrix, media fixtures validation и clean-clone build.
- Этап F: только после успешного CI зафиксировать миграцию в README/CHANGELOG и закрыть соответствующую строку плана.

## 6. Что внедряет этот PR

- docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md — общий 38k-character стандарт организации дерева.
- docs/REORG_PLAN.md — план VentuSample с учётом native-аудио стека.
- scripts/repository-layout-audit.sh — read-only аудит tracked paths.
- .github/workflows/repository-layout-audit.yml — отдельный PR/manual audit.

Существующие CMake targets, исходники, assets, CI-файлы и hygiene-конфигурация не перемещаются и не перезаписываются.

## 7. Условия следующего PR с перемещениями

- [ ] Утверждена карта CMake targets и каталогов.
- [ ] Каждый candidate path проверен по include/import/resource references.
- [ ] Интеграции и audio fixtures обновлены и тестируются.
- [ ] Нативная сборка воспроизводится на чистом клоне.
- [ ] Release workflow публикует те же ожидаемые outputs.
- [ ] Нет смешения перемещений и изменения DSP/generation поведения.
- [ ] Список известных ограничений внесён в PR.

## 8. Граница текущего внедрения

В main не записывались изменения. Не перемещались аудиомодули, исходники, ресурсы или tests. Не добавлялся Python runtime. Не изменялись настройки веток, существующие workflows и история Git. Любое переустройство CMake-графа должно идти отдельной проверяемой волной.
