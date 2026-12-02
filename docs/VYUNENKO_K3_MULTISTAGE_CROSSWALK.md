# DAK × Теория Вьюненко K3

**Связь:** типизированный математический crosswalk для DAK-F-001…DAK-F-018.
**Норматив:** [единый многоступенчатый мост Kaskad](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/ECOSYSTEM_VYUNENKO_MULTISTAGE_BRIDGE.md).
**Источник:** [локальный математический атлас](MATHEMATICAL_FORMALIZATION_ATLAS.md).

## 1. K3 для дискретных системных величин

Адреса, lengths, page counts, offsets, capacities, timestamps, ticks и sequence numbers — точные неотрицательные целые и могут кодироваться K3. State machines, queues, graphs, capabilities, hardware profiles и failure transitions остаются типизированными структурами.

Для n ≥ 0: Val(Enc₁₀₀₀(n)) = n. Знаковые величины кодируются знаком и профилем модуля. Вещественные/непрерывные модели переводятся в rational/fixed-point только вместе с временным шагом, масштабом и границей ошибки.

## 2. Поформульные связи

| Формулы | Связь с K3 | Граница переноса |
|---|---|---|
| DAK-F-001 | Числовые state/action IDs и resource counters — K3 | Transition relation, safety и liveness остаются отдельными свойствами системы |
| DAK-F-002 | Free/Used/Reserved/Managed page counts — точные целые | Равенство требует непересечения и полного покрытия множества страниц |
| DAK-F-003, DAK-F-004 | Границы диапазонов, размеры, alignment и modulo — целые K3 | Overflow-safe arithmetic и q>0 обязательны |
| DAK-F-005, DAK-F-006 | Queue length, capacity и sequence indices — K3 | FIFO — свойство порядка последовательности; конкурентная атомарность отдельно |
| DAK-F-007 | Thread IDs — K3; wait-for relation — граф | Ацикличность текущего графа достаточна только против циклического deadlock в данной модели |
| DAK-F-008 | Capability IDs — K3-элементы typed sets | Включение множеств нельзя заменить суммой идентификаторов |
| DAK-F-009, DAK-F-010 | Deadlines, budgets и clock ticks — целые/рациональные значения | WCET, fairness, wraparound и реальное время требуют platform evidence |
| DAK-F-011, DAK-F-012 | Journal sequence и phase IDs — точные целые | Автомат загрузки и правило commit остаются самостоятельной семантикой |
| DAK-F-013, DAK-F-014 | MMIO/DMA addresses, sizes, alignment — K3 | Capabilities, ownership, IOMMU, coherency и device constraints — отдельные условия |
| DAK-F-015, DAK-F-016 | IPC lengths/sequence и timestamps — K3; LWW сохраняет tuple order | Schema validity, sender capability и deterministic tie-breaking остаются обязательными |
| DAK-F-017 | Время, измерения температуры и мощности можно дискретизировать fixed-point | Непрерывная ODE и физические параметры не становятся точными целыми без модели погрешности |
| DAK-F-018 | Viewport dimensions, event IDs и state IDs — K3 | UI transitions, accessibility и input modality остаются отдельными контрактами |

## 3. KFDS-13

Для каждого DAK-F-ID фиксируются L1 формула/ID; L2 типы состояний и ресурсов; L3 допустимые адреса и ranges; L4 достижимость, fairness и platform assumptions; L5 страницы, ticks, capacities и dimensions; L6 state/transition/invariant/failure decomposition; L7 автоматы, графы, множества и предикаты; L8 K3-представление дискретных полей; L9 баланс ресурсов, монотонность и boundedness; L10 zero-length, overflow, full queue и fault states; L11 platform specialization/fixed-point model; L12 inductive and graph proofs; L13 KVA, model exploration, QEMU and hardware evidence.

## 4. Доказательные границы

K3-THM-001 обеспечивает единственность кодировки целочисленных параметров; K3-THM-002 — сохранение значения при переносе/нормализации. Bounded queue, capability monotonicity, MMIO authorization и scheduler guarantees требуют собственных доказательств DAK. Host/QEMU tests не доказывают поведение физического устройства. Все 18 формул сохраняют статус requires_source_conformance_and_independent_review.