# Инженерное управление Kaskad v1

## 1. Источники истины

| Область | Авторитетный источник |
|---|---|
| Базовая теория | `docs/VYUNENKO_THEORY.md` и действующие математические контракты |
| Синтаксис и семантика K3 | `docs/K3_CANONICAL_SYNTAX.md` и канонические документы ядра |
| Утверждения, зависимости и статусы | `docs/K3_CLAIM_REGISTRY.json`, реестр контрпримеров и доказательные документы |
| Эталонные значения | `docs/K3_REFERENCE_VECTORS.json`, `tests/vectors/` |
| Границы предметной области | `project-contract.json`, `AGENTS.md` |
| Legacy/reference package metadata | `pyproject.toml` |
| Реальная проверка | `.github/workflows/` и датированный отчёт с exact SHA |
| Физическая структура | `docs/REPOSITORY_STRUCTURE_PROFILE.md` и `docs/REPOSITORY_ARCHITECTURE.md` |
| Связь математики и кода | [implementation traceability](IMPLEMENTATION_TRACEABILITY.md) |

Каноническая теория первична. README, сайт, презентационные материалы, схемы и код не создают параллельную версию математической семантики.

## 2. Локальная воспроизводимость

Текущая команда CI для сохраняемого Python reference/bootstrap набора:

```sh
PYTHONPATH=src python -m compileall -q src tests
PYTHONPATH=src python -m unittest discover -s tests -v
```

Эти команды проверяют только существующий compatibility/reference package. Они не являются доказательством Reaper/Pytyliki parity, машинной формализации, универсальной теоремы или готового production инструмента.

## 3. Структура и миграция

Сохраняйте нумерованные тематические входы `docs/01`–`docs/08`. Не создавайте корневой `math/` или параллельный набор ненумерованных тематических каталогов. Инженерные записи, касающиеся вычислительного кода/CI, находятся в `docs/08-computational-evidence/`; математические определения и доказательства остаются в своих тематических разделах.

Новая исполняемая поддерживающая логика принадлежит только Reaper или Pytyliki. Существующие Python/MJS файлы — legacy/bootstrap material: не добавляйте к ним обязательные новые инструменты. Замена возможна только после проверки эквивалентности выходных данных, идентификаторов, ссылок, зависимостей, provenance и CI.

## 4. Математическая и вычислительная дисциплина

- Каждое математическое утверждение имеет домен, кванторы, предпосылки, зависимости, точную формулировку и статус.
- Доказательство, finite exhaustive verification, property-style test, численная оценка и эксперимент — разные виды свидетельств.
- Вычисление никогда автоматически не повышает conjecture до theorem.
- Точность, единицы, режим округления, error bounds, seed, checksum и версия процедуры фиксируются там, где применимо.
- Property-style проверки используют воспроизводимые, ограниченные входные множества и проверяют как корректные, так и отвергаемые случаи.

## 5. Документация и файловая гигиена

Все текстовые материалы UTF-8/LF с финальным переводом строки. Не добавляйте build artifacts, dumps, private data, local environment files, temporary backups или бинарные результаты экспериментов без отдельного provenance/retention решения.

README — краткий вход в корпус; CONTRIBUTING — правила изменения; REPOSITORY_ARCHITECTURE и STRUCTURAL_AND_FACTUAL_ENGINEERING_STANDARD — правила организации и аудита. Команды в документации должны совпадать с реальными workflow/build files.

## 6. CI, безопасность и релизы

Существующие научные и математические workflow являются основными gate для конкретных доменов. Новый repository-quality workflow проверяет только изменённые файлы; он не заменяет theorem/claim graph, foundation, crosswalk или scientific-review gates. Secret scan проверяет полную историю и запускается по расписанию. Dependabot формирует предложения по GitHub Actions/Python build tooling; обновления принимаются только после проверки воспроизводимости.

Conventional Commits используются как форма истории. CHANGELOG отражает shipped engineering changes, а не математический статус. SemVer относится к опубликованной программной/документальной редакции, а не к истинности теории.

## 7. Слияние

Существующие независимые proof/review gates и human approval не ослабляются. Auto-merge допускается только после прохождения всех текущих обязательных CI, проверки exact commit и согласованных review requirements. Локальный JSON ruleset не меняет удалённые настройки GitHub.
