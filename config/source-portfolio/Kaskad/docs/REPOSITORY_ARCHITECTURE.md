# Архитектура математического репозитория Kaskad

> Cascade Edition 1.0.0 · Нормативная карта организации научных материалов.
> **Статус:** архитектурная спецификация репозитория, не математическое доказательство.
> **Канон K3:** \(B=1000\); \(k\) — лексический разделитель; \(S_B\) — отдельный оператор позиционного сдвига.

## 1. Правило разделения

Репозиторий разводит шесть типов материалов: математические объекты и предпосылки; теоремы и доказательства; гипотезы и контрпримеры; эталонные вычисления и эксперименты; типизированные прикладные модели; реально существующий исходный код, тесты и автоматизацию.

Ни один тип свидетельства не повышает автоматически статус другого. Код не является доказательством; ожидаемый вектор не является результатом выполненного теста; описание API не означает, что API реализован; CI проверяет только явно закодированные конечные условия.

## 2. Дерево слоёв

Канонические документы сохраняют установленные пути в docs/. Вложенные каталоги 01–08 — навигационные входы к ним, а не копии теории. Дерево ниже — проверенная карта ключевых артефактов в текущей ревизии документа; оно намеренно не перечисляет все файлы docs/ и все схемы. Количественные срезы и статусы CI всегда нужно читать вместе с SHA датированного аудита, поскольку они относятся к отдельной ревизии.

~~~text
Kaskad/
├── .github/
│   ├── workflows/                         # 20 workflows на снимке аудита
│   └── scripts/
├── assets/
├── book/
│   ├── edition.v1.json
│   ├── edition.v1.schema.json
│   └── ...                                 # редакционные источники и правила
├── docs/
│   ├── 01-foundations/ ... 07-applied-models/
│   ├── 08-computational-evidence/
│   │   ├── IMPLEMENTATION_TRACEABILITY.md
│   │   ├── ENGINEERING_GOVERNANCE_V1.md
│   │   └── adr/                       # engineering-only decision records
│   ├── VYUNENKO_THEORY.md
│   ├── K3_HIGHER_STRUCTURES_AND_SEMANTIC_LAYERS.md
│   ├── VYUNENKO_GRAPH_THEORY.md
│   ├── K3_GRAPH_CATEGORY_SEMIOTIC_SYNTHESIS.md
│   ├── K3_CANONICAL_SYNTAX.md
│   ├── K3_GRAPH_CATEGORY_SEMIOTIC_SYNTHESIS.md
│   ├── CHAPTER_II_CASCADE_BALANCE.md
│   ├── K3_CLAIM_REGISTRY.json
│   ├── K3_PARADIGMATIC_EROSION_METATHEORY.md
│   ├── K3_COUNTEREXAMPLES_AND_BOUNDARIES.md
│   ├── K3_REFERENCE_VECTORS.json
│   ├── REPOSITORY_ARCHITECTURE.md
│   ├── REPOSITORY_STRUCTURE_PROFILE.md
│   ├── STRUCTURAL_AND_FACTUAL_ENGINEERING_STANDARD.md
│   ├── REPOSITORY_ENGINEERING_AUDIT.md
│   └── INDEX.md
├── federation/
├── formal/
│   └── README.md
├── research/
│   └── nijenhuis/
├── schemas/
│   ├── k3-claim-registry.v1.schema.json
│   ├── k3-claim-dependency-graph.v1.schema.json
│   ├── k3-reference-vectors.v1.schema.json
│   └── oplague-k3-model.v1.schema.json
├── src/kaskad_k3/
│   ├── __init__.py
│   ├── core.py
│   ├── review_frontier.py
│   └── proof_frontier.py  # compatibility import
├── tests/
│   ├── vectors/k3-vectors.json
│   ├── test_core.py
│   ├── test_vectors.py
│   └── test_review_frontier.py
│   └── README.md
├── scripts/
│   ├── generate-k3-claim-dependency-graph.mjs
│   ├── generate-structural-claim-dependency-graph.mjs
│   ├── sync-vyunenko-docs.mjs
│   ├── sync_vyunenko_docs.mjs              # legacy wrapper
│   ├── validate-book-edition.mjs
│   ├── validate-foundation.mjs
│   ├── validate-framework-mathematics.mjs
│   ├── validate-gauss-sea.mjs
│   ├── validate-integer-multiplicity-evidence.mjs
│   ├── validate-k3-contract.mjs
│   ├── sync-vyunenko-docs.mjs
│   ├── validate-book-edition.mjs
│   └── verify-repository-structure.sh
│   └── generate-k3-claim-dependency-graph.mjs
│   └── README.md
├── site/
├── src/
│   └── kaskad_k3/
│       ├── __init__.py
│       ├── arithmetic.py
│       ├── core.py                    # compatibility facade
│       ├── proof_frontier.py
│       ├── right_zero_words.py
│       ├── serialization.py
│       ├── syntax.py
│       └── terminal.py
├── tests/
│   ├── framework-mathematics.test.mjs
│   ├── test_core.py
│   ├── test_k3_claim_graph.py
│   ├── test_review_frontier.py
│   ├── test_right_zero_words.py
│   ├── test_terminal.py
│   ├── test_vectors.py
│   ├── vectors/k3-vectors.json
│   └── README.md
├── AUTHORS.md
├── CITATION.cff
├── CITATION.bib
├── CONTRIBUTING.md
├── LICENSE
├── project-contract.json
├── quality-computation.json
├── quality-mathematics.json
├── SECURITY.md
└── README.md
~~~

## 3. Назначение слоёв

| Слой | Вход | Что хранится |
|---|---|---|
| 01 · Основания | docs/01-foundations/README.md | Постулаты, определения, алфавит, типы и границы |
| 02 · Ядро | docs/02-core-theory/README.md | Каноническая семантика, арифметика и нормализация |
| 03 · Доказательства | docs/03-proofs-and-theorems/README.md | Формулировки, доказательства, зависимости и статусы |
| 04 · Алгебра и топология | docs/04-algebra-and-topology/README.md | Кольца, делимость, CRT, метрики, комплексы, гомологии, пучки и высшие структуры |
| 05 · Crosswalk | docs/05-classical-crosswalk/README.md | Классические соответствия, источники и атрибуция |
| 06 · Открытые задачи | docs/06-open-problems/README.md | Гипотезы, контрпримеры, ограничения и вопросы |
| 07 · Прикладные модели | docs/07-applied-models/README.md | DAK, Reaper, Pytyliki, VentuSample и OPlague |
| 08 · Вычислительные свидетельства | docs/08-computational-evidence/README.md, IMPLEMENTATION_TRACEABILITY.md, ENGINEERING_GOVERNANCE_V1.md, adr/ | Векторы, код, тесты, эксперименты, CI и инженерная прослеживаемость без смешения с доказательствами |

## 4. Источники истины

- Теория: docs/VYUNENKO_THEORY.md.
- Прикладная модель логарифмически-каскадного отклика Φ: docs/KASKAD_LOGARITHMIC_CASCADE_PHI_MODEL.md; она не меняет аксиомы K3 и сохраняет статус прикладной модели.
- Сводная математико-вычислительная карта: docs/KASKAD_MATHEMATICAL_COMPUTATIONAL_CORE.md; она связывает основные формулы, области определения, инварианты и вычислительные границы, но не заменяет канонические теоретические документы и реестры.
- KFW: docs/FRAMEWORK_MATHEMATICS.md; термины: docs/FRAMEWORK_SYSTEM.v1.json; контракт: schemas/kaskad-framework-system.v1.schema.json; проверка структуры: scripts/validate-framework-mathematics.mjs.
- KASKAD-RFM: docs/REPOSITORY_FUNCTIONAL_MATHEMATICS.md; машинная модель: docs/REPOSITORY_FUNCTIONAL_MODEL.v1.json; схема: schemas/kaskad-repository-functional-model.v1.schema.json. Схема является нормативным машинным контрактом; исполняемая проверка реестра остаётся обязательством для нативного Reaper/Pytyliki-инструмента.
- Графо-категориально-семиотическая модель локальных паспортов и эффектов: docs/K3_GRAPH_CATEGORY_SEMIOTIC_SYNTHESIS.md.
- Синтаксис: docs/K3_CANONICAL_SYNTAX.md.
- Статусы и зависимости: docs/K3_CLAIM_REGISTRY.json.
- Контрпримеры: docs/K3_COUNTEREXAMPLES_AND_BOUNDARIES.md.
- Ожидаемые значения: docs/K3_REFERENCE_VECTORS.json.
- Схемы данных: schemas/.
- Сохраняемый legacy/bootstrap reference package: `src/kaskad_k3/` (Python); `syntax.py`, `arithmetic.py`, `serialization.py` и `terminal.py` владеют своими областями, а `core.py` остаётся совместимым фасадом. Это не целевая архитектура новых инструментов.
- Текущие тесты и фикстуры: tests/; Python-набор остаётся проверкой совместимости до подтверждённой миграции.
- Существующие валидаторы и интеграционная автоматизация: scripts/ и .github/workflows/; Python/JavaScript/MJS-файлы в этой области считаются legacy/bootstrap и не являются разрешением добавлять новые инструменты на этих языках.
- Статический обзорный сайт: site/index.html и site/styles.css; это навигационный/визуальный слой, не нормативный источник математической семантики.

Канонические документы не копируются в новые каталоги: индексные README ведут к единственному нормативному месту. Перемещение существующего документа требует отдельного атомарного обновления всех локальных ссылок, реестров, workflow и активных веток.

Политика языковой миграции: новые исполняемые вспомогательные средства принадлежат только Reaper и Pytyliki. Существующий Python/MJS-код сохраняется для совместимости до появления замены с эквивалентными проверенными результатами, теми же стабильными идентификаторами, ссылками, зависимостями и provenance. Текущие CI-проверки старого инструментария подтверждают только конкретный запуск на конкретном commit; они не доказывают завершение миграции или математические утверждения. Каталог `site/` не входит в вычислительное ядро и не расширяет предметную область Kaskad.

## 5. Машинная формализация

Каталог formal/ зарезервирован для будущей машинной формализации. На текущей ревизии не принят Lean, Coq, Agda, Isabelle или SMT toolchain. Ни одно утверждение реестра не объявляется machine-checked. Ручные доказательства расположены в теории и специализированных главах.

Выбор proof assistant требует определить логику, библиотеки, импортируемые аксиомы, соответствие claim ID формальным именам теорем, версии инструментария и воспроизводимый CI-процесс. Пустой каталог или placeholder-файл не является формализацией.

## 6. Связанные контракты

- [Карта документов](INDEX.md)
- [Реестр утверждений](K3_CLAIM_REGISTRY.json)
- [Контрпримеры](K3_COUNTEREXAMPLES_AND_BOUNDARIES.md)
- [Формальная эпистемика](FORMAL_EPISTEMIC_AND_PROOF_FRAMEWORK.md)
- [Научный стандарт](SCIENTIFIC_MATHEMATICAL_DOCUMENTATION_STANDARD.md)
- [Контракт проекта](../project-contract.json)


## 7. Самостоятельная структурная теория KASKAD-SIT

Теория структурных инвариантов и преобразований имеет отдельный канонический источник и самостоятельный реестр утверждений:

- `docs/STRUCTURAL_INVARIANTS_AND_TRANSFORMATIONS.md` — формальный язык, типы, аксиомы, разности, спектральные характеристики, инволюции, доказательства и открытые задачи.
- `docs/STRUCTURAL_CLAIM_REGISTRY.v1.json` — определения, аксиомы, теоремы, гипотезы и контрпримеры KASKAD-SIT.
- `docs/STRUCTURAL_CLAIM_DEPENDENCY_GRAPH.v1.json` — производный DAG реестра.
- `schemas/kaskad-structural-claim-registry.v1.schema.json` и `schemas/kaskad-structural-claim-dependency-graph.v1.schema.json` — контракты машиночитаемых записей.
- `scripts/validate-structural-claims.mjs` и `scripts/generate-structural-claim-dependency-graph.mjs` — проверка реестра и воспроизводимая генерация графа.

Реестр KASKAD-SIT не смешивается с `docs/K3_CLAIM_REGISTRY.json`: теория имеет отдельную сигнатуру, область и версии. Взаимные ссылки допустимы только при явной записи отображения и его доказанных свойств. CI проверяет структуру данных и ацикличность записанных ссылок; он не доказывает истинность теорем или согласованность всей теории.

## 8. Книжный издательский слой

Каталог `book/` содержит отдельную книжную идентичность Kaskad, редакционную политику, содержание томов, дорожную карту, машиночитаемый паспорт и схему паспорта. Он не является вторым хранилищем нормативной математики.

- `book/edition.v1.json` выбирает канонические источники и режим включения.
- `book/edition.v1.schema.json` описывает структуру паспорта.
- `scripts/validate-book-edition.mjs` проверяет идентичности, права, ссылки на источники, режимы включения и собирает редакционную рукопись с provenance-манифестом.
- `.github/workflows/book-preflight.yml` выполняет предварительную проверку при изменениях книжного слоя и прикладывает рукопись как временный артефакт.

Канонические математические материалы остаются в `docs/`. Книжный выпуск имеет независимую редакционную версию и не повышает эпистемический статус теорем.

## 9. Математическая модель функциональности репозитория

KASKAD-RFM описывает снимок репозитория как типизированный набор версионированных артефактов, возможностей, зависимостей, инвариантов, ресурсных ограничений, свидетельств и provenance:

\[\mathsf R_v=(A_v,\tau_v,\nu_v,\Delta_v,\mathcal C_v,\mathcal D_v,\mathcal I_v,\mathcal B_v,\mathcal E_v,\mathcal P_v).\]

Нормативный источник — [математическая модель функциональности](REPOSITORY_FUNCTIONAL_MATHEMATICS.md); машиночитаемый реестр — [REPOSITORY_FUNCTIONAL_MODEL.v1.json](REPOSITORY_FUNCTIONAL_MODEL.v1.json); схема — [kaskad-repository-functional-model.v1.schema.json](../schemas/kaskad-repository-functional-model.v1.schema.json).

Модель включает двадцать координат: инвентаризацию функций, характеристики, архитектуру, динамику, семейства функций, аксиомы, композицию, механизмы, программные и операционные возможности, компоненты, подсистемы, инструменты, параметры, workflow, полноту, потенциал, ограничения, refinement и свидетельства.

Полнота задаётся восьмимерным вектором. Статусы DONE, PARTIAL, STUB, MISSING и DEPRECATED описывают реализацию, а UNASSESSED — состояние оценки. Документированная или запланированная функция не считается реализованной. Все двадцать координат текущей редакции имеют PARTIAL; параметрический профиль дополнительно UNASSESSED.

KASKAD-RFM описывает сам научный репозиторий и не расширяет проект до продуктовой разработки. Аксиомы K3 и KFW остаются независимыми и неизменными.

## 10. Claim review planning

The existing legacy reference package keeps claim-review planning in
`src/kaskad_k3/proof_frontier.py`. The precise API name is
`build_review_frontier`; `build_proof_frontier` remains an identity alias
for callers that use the v0.2 name. No new Python module or test runner is
introduced. The planner orders review tasks from declared dependency and
status metadata only; it does not prove claims or alter their evidence status.
