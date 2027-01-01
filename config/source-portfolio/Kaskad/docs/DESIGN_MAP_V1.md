# Kaskad — дизайнерская карта v1

**Область действия:** исследовательский индекс, математическая документация, атлас K3, реестры утверждений, вычислительные свидетельства и редакционные материалы.  
**Основной маршрут:** Locate the claim in the research atlas → Read its definitions, domain and assumptions → Inspect the formal statement and dependency graph → Review the proof or declared open obligation → Check counterexamples and computational evidence → Record the exact version and evidence boundary.

## Информационная архитектура

Исследовательский атлас → Программы → Каноническая теория → Определения и обозначения → Утверждения и зависимости → Доказательства → Контрпримеры → Вычислительные свидетельства → Источники и версии.

## Маршрут читателя

1. Locate the claim in the research atlas
2. Read its definitions, domain and assumptions
3. Inspect the formal statement and dependency graph
4. Review the proof or declared open obligation
5. Check counterexamples and computational evidence
6. Record the exact version and evidence boundary

## Карта поверхностей

### Research atlas and index (atlas)

Orient the reader by research programme, canonical source and evidence status

- topic and programme index
- canonical reading routes
- document type labels
- source and version metadata

### Theory and definitions (theory)

Present objects, notation and assumptions before derived statements

- definition blocks
- notation and domain panel
- assumption list
- cross-reference navigation

### Claim registry (claims)

Expose stable IDs, status and dependency relationships

- claim identity
- statement type
- status text
- dependency graph

### Proofs and counterexamples (proofs)

Keep proof obligations and negative evidence visible

- proof body
- assumption ledger
- counterexample block
- open obligation list

### Computational evidence (computation)

Make finite experiments reproducible without overstating what they prove

- input vector and version
- method and environment
- expected/observed result
- scope and limitations

### Research programmes (programmes)

Separate distinct theories until a formal mapping is defined

- programme identity
- formal crosswalk
- shared vs local definitions
- open research questions

![Kaskad design map](../assets/identity/design-map.svg)

## Семейства компонентов и состояния

editorial-atlas-shell · toc-rail · claim-card · statement-type-label · status-text · assumption-panel · definition-block · proof-block · counterexample-panel · dependency-graph · evidence-table · source-version-chip.

Словарь статусов: definition · axiom · theorem-proved · theorem-unreviewed · conjecture · open-problem · counterexample · computational-result · test-pass · test-fail · independent-review-pending · superseded.

Утверждение отображается с устойчивым ID, типом, текстовым статусом, предпосылками, зависимостями и источниками. Статус не выводится из цвета. Вычислительный результат отделяется от доказательства; открытая задача не выглядит как теорема.

## Композиция и адаптивность

- **Desktop:** редакционная колонка чтения, постоянное содержание слева, контекст утверждения/свидетельства справа.
- **Tablet:** одна колонка чтения со сворачиваемыми панелями содержания и источников.
- **Compact:** последовательный поток; ID утверждения и статус остаются рядом с формулировкой.
- Формулы должны оставаться читаемыми и не сжиматься ради карточной сетки. Сложные графы получают отдельную легенду и доступное текстовое описание.

## Навигация и визуализация зависимостей

Графы различают предпосылки, выводы и перекрёстные соответствия; направление и тип ребра подписаны. У каждого вычислительного свидетельства есть входной вектор, версия, метод и граница применимости. Контрпримеры индексируются наравне с подтверждающими материалами.

## Доступность и движение

Контраст обычного текста не ниже 4.5:1, крупного текста и фокуса — 3:1; видимый 2 px фокус, клавиатурная навигация, текстовые альтернативы диаграммам и уважение reduced-motion. Цвет никогда не является единственным носителем эпистемического статуса.

## Карта внедрения дизайн-системы

| Слой | Контракт | Правило применения |
|---|---|---|
| Бренд | нефритовый каскад и словесный знак | сохранять Jade / Ruin / Obsidian |
| Типографика | редакционный serif + UI sans + math/code mono | формулы и код не стилизовать как обычный текст |
| Индекс | программы, темы и версии | отделять канонический источник от производного издания |
| Утверждение | ID, тип, статус, предпосылки | статус всегда текстовый |
| Доказательство | шаги, ссылки, открытые обязательства | не подменять вычислительным тестом |
| Контрпример | условия и точная область действия | показывать как полноценное свидетельство |
| Вычисление | входы, метод, версия, результат | указывать конечную область проверки |
| Источник | версия, provenance, история | сохранять точную ссылку и версию |

## Критерии проверки

Запустить python tools/validate_identity_map.py. Проверить обе темы, keyboard-only навигацию, длинные формулы, масштабирование текста 200%, reduced motion и текстовые статусы при отключённом цвете. Выборочно проверить граф зависимостей, карточку теоремы, открытой задачи, контрпримера и вычислительного результата. Убедиться, что визуальная система не меняет формулировки, реестры или статус математических утверждений.