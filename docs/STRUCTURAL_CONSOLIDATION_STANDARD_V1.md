# Structural consolidation, joining and absorption standard

**Identifier:** SCJA-1  
**Applies to:** DAK, Pytyliki, Reaper, OPlague and VentuSample  
**Adoption model:** Inventory → Model → Pilot → Verify → Adopt → Measure

## 1. Purpose and interpretation

This standard turns the supplied vocabulary of compaction, joining and absorption into a controlled engineering method. The words describe related but non-identical operations. They are not a command to merge every module, compress every file or centralize every responsibility.

The objective is a denser and more coherent system **without loss of semantics, ownership, provenance, compatibility, security boundaries or evidence**. Every structural change must have a named owner, a reason, an observable baseline and a reversible migration path where behavior or public interfaces can change.

The vocabulary is interpreted by engineering analogy. Physical or chemical meanings are not asserted to be literal software mechanisms.

## 2. Canonical vocabulary groups

| Group | Supplied terms | Engineering interpretation |
|---|---|---|
| **Densification and compaction** | Сгущение, Концентрирование, Компактирование, Компактизация, Сжатие, Сплотнение, Сближение, Утрамбовывание, Утеснение, Спрессовывание, Прессование, Структурное сжатие, Повышение плотности, Уменьшение пустотности, Денсификация, Укрупнённая компоновка, Концентрация элементов | Reduce accidental duplication, fragmentation, unnecessary indirection and empty structural space. Preserve meaningful module boundaries, readable source and independent failure domains. |
| **Joining and cohesion** | Соединение, Сцепление, Скрепление, Сращивание, Слипание, Смыкание, Связывание, Адгезия, Коалесценция, Объединение, Состыковка, Сопряжение, Конъюгация, Клеевое соединение, Межкомпонентное связывание, Структурное объединение, Молекулярное сцепление, Формирование связей | Connect components through explicit, typed, versioned contracts and adapters. Improve cohesion while preventing dependency cycles and hidden shared state. |
| **Absorption and incorporation** | Абсорбция, Адсорбция, Сорбция, Имбибиция, Ассимиляция, Усвоение, Впитывание, Вбирание, Втягивание, Вовлечение, Инкорпорация, Интеграционное включение, Рецепция | Adopt a reusable responsibility, data source or capability into its authoritative owner through a documented boundary. Preserve source identity, provenance and ownership; do not copy internals blindly. |
| **Integration and structural stabilization** | Консолидация, Стабилизация структуры, Интегрирование, Интеграция, Гомогенизация | Reconcile contracts, naming, lifecycle and verification conventions where compatible. Stabilize interfaces and state transitions; do not erase legitimate domain-specific differences. |
| **Accumulation and transformation** | Аккумуляция, Накопление, Поглощение энергии, Растворение, Переработка, Утилизация | Aggregate bounded measurements or records with origin, time, units and retention rules. Transform or retire obsolete material only after consumer, migration, provenance and rollback checks. |

The repeated term **Консолидация** is one concept, not two independent requirements. The term **Утеснение** is retained as supplied; a project must define its intended meaning before treating it as a technical operation.

## 3. Required engineering operations

### 3.1 Inventory before compaction

Build a bounded inventory of the affected modules, files, public symbols, schemas, generated artifacts, workflows, data stores and cross-repository consumers. Identify the source of truth and the accountable owner for each item.

Classify apparent duplication as one of: identical content, equivalent behavior, overlapping responsibility, compatibility adapter, generated output, historical evidence or intentionally independent implementation. Similar names alone do not prove duplication.

### 3.2 Densification without destructive compression

- Remove confirmed duplicate definitions, stale references and genuinely orphaned artifacts only after searching all consumers.
- Consolidate repeated configuration behind one authoritative schema or owner when the projects share the same semantics.
- Keep source code readable. Minification, opaque one-letter naming, giant files and monolithic modules are not accepted as structural compaction.
- Do not combine modules that change for different reasons, have different privilege levels, require different timing guarantees or have independent failure/recovery needs.
- Keep generated, vendored and fixture material attached to its actual source of truth.

### 3.3 Joining through explicit contracts

- Connect repositories and modules through named owners, typed data shapes, explicit versions, bounded inputs and defined error behavior.
- Prefer adapters at stable boundaries over importing another component's private implementation.
- Define ordering, cancellation, partial-failure, retry, ownership and shutdown behavior for connected workflows.
- Reject dependency cycles or record a narrowly justified exception with an exit condition.
- Do not use shared mutable state as a shortcut for integration.

### 3.4 Controlled absorption of responsibilities

A capability may be absorbed only when one component is clearly the best owner and the existing behavior can be characterized. Move the implementation or data ownership once; retain compatibility facades only for a defined migration period. Record the old owner, new owner, mapping, version and retirement condition.

A consumer may absorb a *contract* or *capability*; it must not silently absorb another project's release process, license obligations, safety policy or authority over source data.

### 3.5 Homogenization with domain boundaries

Unify terminology, schema conventions, error envelopes, documentation patterns and CI evidence where they describe the same concept. Keep language rules, numeric formats, audio semantics, hardware boundaries and mathematical notation specific to their domain.

A shared convention is not permission to replace a project-native implementation with a generic framework.

### 3.6 Accumulation, processing and retirement

Aggregated data must retain source identity, timestamps or sequence position, units, version, uncertainty and conflict information when those properties matter. Bound queues, histories, report sizes, recursion, memory and retention. Keep telemetry local by default and redact sensitive identifiers.

Dissolving or disposing of a legacy component means a controlled deprecation and retirement process: inventory references, publish a migration path, preserve required evidence, verify parity, then remove only when the owner and consumers agree that the old path is no longer needed. It never means deleting inconvenient evidence.

## 4. Execution sequence

1. **Inventory:** record exact base commit, paths, owners, dependency edges, consumers, source-of-truth files and current tests.
2. **Model:** state what is duplicated, fragmented, coupled, absorbed or accumulated; distinguish defect from stylistic preference.
3. **Pilot:** choose one small, representative slice with low migration risk. Define expected behavior and rollback before editing.
4. **Verify:** compare before/after outputs, public contracts, ordering, precision, resource use and failure behavior. Run relevant tests and CI on the exact change.
5. **Adopt:** migrate dependent consumers in dependency order; maintain compatibility where required.
6. **Measure:** report observed changes and residual risks. Keep a direction as not_assessed, planned or not_applicable when evidence does not support implemented.

## 5. Measurement and acceptance

Record applicable before/after measures rather than inventing universal target values:

- duplicate implementations, duplicated configuration and repeated documentation;
- orphaned files, broken links, generated artifacts without an identified source;
- dependency edge count, cycles and number of private cross-module imports;
- number of canonical sources for a shared contract;
- compatibility and conformance test results, including malformed and boundary inputs;
- build, runtime, memory, storage and latency measurements under the same declared workload;
- source provenance, data lineage, resource ceilings and recovery evidence.

A structural change is accepted only when it improves a named measure or resolves a demonstrated ownership/compatibility defect, preserves required behavior, updates the owner document and consumers, and passes relevant checks. A smaller file count or fewer lines alone is not evidence of improvement.

## 6. Non-negotiable guardrails

1. Preserve public APIs, ABI, schema versions, stable identifiers, serialization, deterministic ordering, timing, numeric precision and observable behavior unless a versioned migration explicitly changes them.
2. Do not merge separate trust, privilege, safety, resource or failure domains for cosmetic compactness.
3. Do not delete, overwrite or rename sources, generated artifacts, research evidence or third-party materials without a provenance and consumer audit.
4. Do not introduce a service, dependency, runtime, network path or generic framework solely to satisfy a vocabulary item.
5. Keep hardware and driver operations read-only by default; privileged mutations require explicit authorization, narrow scope and recovery.
6. Do not infer successful integration from a document, stub, directory or manifest entry. Require source and verification evidence.
7. Keep pull requests focused, reversible and dependency-ordered. Do not bypass review, required checks or protected branches.

## 7. Project-specific application

| Repository | Primary consolidation target | Mandatory boundaries |
|---|---|---|
| **DAK** | Reconcile Reaper-owned policy/orchestration with Pytyliki-owned native mechanisms; reduce duplicate service and configuration definitions around authoritative contracts. | Keep boot, kernel, driver and hardware mechanisms separate from user-space policy. Preserve boot/ELF, storage, syscall, IPC and security contracts. |
| **Pytyliki** | Consolidate read-only CPU/ISA/XSTATE, memory, diagnostic and metric ownership; make native ABI and measurement records coherent. | Preserve hardware read-only behavior, bounded measurement, numeric units/precision and C ABI v1. Application policy remains outside Pytyliki. |
| **Reaper** | Consolidate frontend, canonical IR/Span/SourceMap, module, VM and native-boundary contracts around explicit stage ownership. | Do not collapse compiler stages with distinct semantics. Keep native loading/capabilities explicit, bounded and versioned; preserve Reaper as the language owner. |
| **OPlague** | Consolidate device inventory, bounded package inspection, normalized metrics and deterministic report composition around canonical evidence records. | Inspection remains read-only. Never install/load drivers, execute or extract untrusted payloads, write the registry or mutate devices. |
| **VentuSample** | Consolidate repeated offline DSP operations, deterministic render flow, effect-graph contracts and versioned sample-pack manifests. | Preserve seed reproducibility, PCM/WAV semantics, channel/sample ordering and manifest compatibility. Offline rendering is not real-time playback or plugin hosting. |

Cross-repository connections are contract-driven: Pytyliki ↔ Reaper native ABI/diagnostics, OPlague → Reaper versioned snapshots, and VentuSample → Reaper sample-pack metadata. Each edge retains its producer, consumer, schema/version, failure semantics and evidence. DAK integrates these capabilities through its own adapters; it does not absorb the source repositories or their private implementation.

## 8. Status of this standard

This document establishes the required method and project boundaries. It does **not** claim that a repository-wide code compaction, module merge, migration, performance improvement or retirement has already happened. Each concrete change must be recorded and verified in its own reviewable pull request.
