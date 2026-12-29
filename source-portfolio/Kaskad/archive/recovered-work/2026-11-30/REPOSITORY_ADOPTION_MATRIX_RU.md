# Kaskad / K3 — матрица внедрения по репозиториям

**Основание:** обзор доступных репозиториев GitHub `Ivan-VHS` на 2026-11-28 и пользовательские архитектурные требования.  
**Статус:** план адаптации; K3 не считается уже реализованной ни в одном проекте.

## 1. Общая схема владения

| Уровень | Владелец | Ответственность |
|---|---|---|
| Семантика и версия | Kaskad common spec | Одно определение значения, grammar, canonical form, arithmetic and errors |
| Языковая поверхность | Reaper | K3 tokens/literals, AST, typed IR, diagnostics, constant folding |
| Числовые и hardware-facing проверки | Pytyliki | Independent native validation, metrics and memory-safe numeric utilities |
| Системные policy/config contracts | DAK | Compile-time and policy values, bounds, memory/queue/timer contracts |
| Device evidence / telemetry | OPlague | Exact integer counters, resource limits and display formatting |
| Audio/offline media | VentuSample | Frame/event counts, buffer and manifest limits; no K3 in sample-value hot loops |

Одинаковая семантика не требует единой двоичной библиотеки. Каждый репозиторий сохраняет свою архитектуру и язык, а эквивалентность проверяется общими golden vectors и независимыми тестами.

**PytyRe — взаимосвязанный инженерный контур.** Reaper и Pytyliki нельзя внедрять как два независимых необязательных клиента: Reaper задаёт языковую семантику, exact constant evaluation и typed IR; Pytyliki проверяет тот же контракт в нативной C11-среде, аппаратных диапазонах и числовых утилитах. Изменения grammar, canonicalization, overflow или error codes должны синхронно проходить их двусторонние conformance tests. Разделение обязанностей не означает разделения математического стандарта.

## 2. Reaper — language/compiler owner

### Подтверждённая текущая основа

В README и `LANGUAGE.md` описаны lexer/parser, AST, Python reference runtime, ограниченный native C17/AOT track, static type analysis, integer operations, source diagnostics и явные ограничения runtime. `docs/ARCHITECTURE.md` описывает отдельные lexer, runtime, native C17, MOST/QCS frontends, adapters и tests. Полная native parity не заявлена.

### Роль Kaskad

1. Добавить `KLiteral`/`K3Literal` как отдельный лексический вид, не переопределяя обычные десятичные integer literals.
2. Сохранить исходную строку, `Span`, SourceMap и профиль strict/normalize.
3. Вычислять literal как exact compile-time integer / limb sequence.
4. Выполнять constant folding в точной арифметике до явного назначения типа.
5. На type-check стадии проверять диапазон `u8…u128`, `i8…i128` и target-specific address types.
6. На lowering преобразовывать в стандартный target integer, не передавая K3-текст в ABI.
7. Применять одинаковые K3 semantics в reference runtime и native C17 path; паритет отмечать только после conformance.
8. MOST может канонизировать keywords, но не должен транслитерировать латинский `k` в кириллическую `к`.
9. Reaper Studio/LSP/DAP должны показывать group-span diagnostics и canonical preview.

### Предлагаемые пути

- `docs/KASKAD_MATHEMATICAL_STANDARD_RU.md` или ссылка на общий документ;
- `docs/KASKAD_LANGUAGE_INTEGRATION.md`;
- `language/` lexer/parser/AST implementation;
- `tests/` strict/normalize/property/overflow tests;
- `schemas/k3-conformance.v1.json` или vendored golden corpus.

### Не делать

Не считать это поддержкой произвольной точности в runtime, пока ограничение и representation не реализованы. Не менять смысл `k` между flow/classic/MOST syntax. Не делать float fallback при переполнении.

## 3. Pytyliki — numerical/hardware contract owner

### Подтверждённая текущая основа

README и contract описывают C11 core, bounded benchmarks, CPU/memory measurements, source diagnostics, numerical vector/distance/geometry/quadratic-form metrics, arena/pool utilities, timer model, simulated MMIO, memory-span checks, caller-owned buffers и versioned C ABI. Physical MMIO backend не поставляется.

### Роль Kaskad

1. Реализовать C11 conformance utility как bounded parser/formatter для тестов, конфигураций и CLI.
2. Использовать K3 в описаниях размеров, количества операций, memory spans, timer counts, benchmark-run counts, buffer capacities и compile-time target constants.
3. До любой записи в `u32/u64/uintptr` выполнять checked range conversion.
4. Использовать caller-owned/static buffers; лимит числа групп проверять до обработки.
5. Сохранять существующие `pytyliki.c-abi.v1` аргументы и layout. Если K3 API будет экспортироваться, оформить отдельный versioned API.
6. Добавить K3 cases в CTest и differential tests против Reaper semantics.
7. Для float-based vector/geometry metrics продолжать использовать установленные finite-value policies; K3 — только для целых параметров, счетчиков и границ.
8. Wrap-safe timer arithmetic остаётся арифметикой по модулю `2^w` для конкретной ширины счётчика; K3 не заменяет правила переполнения hardware timer и не меняет доказанные half-range bounds.

### Предлагаемые пути

- `docs/KASKAD_INTEGRATION.md`;
- `src/k3_integer.h`, `src/k3_integer.c` (только после отдельного design review);
- `tests/test_k3_integer.c`;
- `contracts/k3-conformance.v1.json` или ссылка/копия общего corpus;
- versioned C ABI surface только при реальной межпроцессной/межъязыковой потребности.

### Не делать

Не парсить K3 в IRQ, ISR, timer callback или MMIO critical section. Не выделять динамическую память без лимита. Не использовать saturation silently вместо сообщения о выходе диапазона. Не превращать fake MMIO в physical register access.

## 4. DAK — OS/policy owner

### Подтверждённая текущая основа

README обозначает DAK как Reaper-first OS project, Stage 1 x86_64/QEMU verified: Limine handoff, Boot Info v1, early 4 KiB frame, serial marker/halt. Reaper policy contracts описаны как reference contracts, native kernel enforcement ещё не завершено. Host-native Qt desktop отдельно от Stage 1 kernel. Architecture содержит memory ranges, arena limits, task/worker budgets, bounded queues, IPC, capabilities, telemetry and driver boundaries. Native boot stage не является полноценной ОС.

### Роль Kaskad

1. Использовать K3 в build-time/compile-time constants, Reaper policy values, memory-size budgets, queue byte limits, timer intervals, task quotas and telemetry display.
2. На границе `Boot Info v1` преобразовывать и проверять число в конкретную фиксированную ширину до передачи низкоуровневой части.
3. K3-парсер не должен выполняться в exception handler, IRQ, early boot path или на пути, где allocator ещё недоступен.
4. В ядре хранить значения обычными `u32/u64/uintptr` и имеющимися contracts; source map/diagnostics остаются в build/tooling layer.
5. Не менять Boot Info v1, stage-1 serial protocol, x86_64 exception-frame layouts и существующие ABI из-за K3.
6. Для desktop/terminal допускается показывать telemetry counters в K3, но экспортированные versioned contracts сохраняют существующие поля и значения.

### Предлагаемые пути

- `docs/KASKAD_SYSTEM_INTEGRATION.md`;
- Reaper policy test fixtures;
- config-schema tests;
- optional UI formatter and CLI display tests.

### Не делать

Не объявлять Stage 1 готовой K3-capable OS до интеграции компилятора и kernel boundary. Не использовать произвольную точность в interrupt context. Не заменять двоичный memory-map contract текстовой K3-записью.

## 5. OPlague — evidence/telemetry owner

### Подтверждённая текущая основа

README описывает local read-only device inventory, bounded INF/ZIP/UDRV metadata inspection, normalized hardware-ID candidate matching, local metrics and source-attributed GPU telemetry. `docs/ORTHOGONAL_METRIC_DIAGNOSTICS.md` включает Euclidean/weighted distance, dot/cosine/angle, mean/sample variance and covariance-qualified variance composition. Результаты не являются vendor certification or driver ranking.

### Роль Kaskad

1. Использовать K3 для точных integer counts, package/archive sizes, entry limits, report sequence numbers, resource budgets and display of integer GPU counters.
2. Для imported JSON-полей с K3-строкой вводить новое версионированное поле/schema; не менять тип уже существующего числового поля без миграции.
3. Hashes, hardware IDs, signatures and fingerprints остаются byte/string identifiers, не переинтерпретируются как K3 values.
4. Floating-point metrics остаются float и проверяются на finite values; K3 используется только для integer dimensions/weights/counters, если типы того требуют.
5. Сохранять read-only boundary: K3 не даёт разрешений на driver install/load/write.
6. Проверять archive limits и `K3_MAX_GROUPS` до выделения/обработки данных.

### Предлагаемые пути

- `docs/KASKAD_TELEMETRY_INTEGRATION.md`;
- schema additions only with explicit version bump;
- tests for parse bounds, telemetry counter display, JSON roundtrip and large integer loss prevention.

### Не делать

Не выдавать K3-строку за подпись/доказательство подлинности. Не превращать K3 display formatting в изменение evidence snapshot. Не заменять статистические вычисления точной целочисленной арифметикой, если математическая модель действительно вещественная.

## 6. VentuSample — audio/media owner

### Подтверждённая текущая основа

README описывает offline procedural generation, C++20 core, C11 DSP layer, PCM16 WAV import/export, deterministic offline DSP, bounded frame counts and versioned packs. `docs/QUANTUM_AUDIO_ENGINE.md` задаёт float sample processing, finite-value validation and buffer contracts. `docs/MIDI_AND_RESAMPLING.md` описывает bounded frame counts, sample-rate conversion and MIDI event limits. `docs/OFFLINE_SPECTRUM_ANALYSIS.md` описывает bounded radix-2 FFT.

### Роль Kaskad

1. Использовать K3 в sample/frame counts, MIDI ticks, event counts, total frames, WAV byte lengths, pack size limits, chain lengths and UI reporting.
2. Преобразовывать значение в `size_t/u32/u64` с checked bounds перед индексированием, allocation или buffer access.
3. Sample values remain PCM16 or internal float; K3 не кодирует амплитуды и не входит в per-sample DSP loop.
4. Sample rate remains an explicitly typed integer parameter (Hz), not a unitless magnitude in UI-only text.
5. Transactional DSP behavior remains unchanged: errors before replacing caller audio buffers.
6. Exported pack schemas use K3 strings only if the relevant field is explicitly versioned; existing manifests remain stable.

### Предлагаемые пути

- `docs/KASKAD_AUDIO_INTEGRATION.md`;
- tests for frame-count formatting, bounds, MIDI tick counts and schema compatibility;
- optional K3 display layer in offline reports.

### Не делать

Не добавлять arbitrary precision to audio hot paths. Не вводить float-to-K3 implicit rounding. Не обещать real-time processing based on K3 integration: current documented pipeline is offline.

## 7. Cross-repository conformance and dependency order

Recommended adoption order:

1. Freeze common K3 semantic corpus and error codes.
2. Implement Reaper lexer/parser/constant evaluation and tests.
3. Implement Pytyliki native bounded parser/formatter and differential tests.
4. Integrate Reaper policy values into DAK build/config tests without touching the kernel ABI.
5. Add OPlague and VentuSample display/schema adapters where there is an actual consumer need.
6. Add a federation CI job that runs each repository's conformance target against the same corpus/version hash.
7. Publish only after all target implementations have reproducible test logs and a clear status matrix.

### Shared contracts

- Spec version: `kaskad.k3.integer.v1`.
- Common test corpus: `k3-conformance.v1.json`.
- Required invariants: parse/format roundtrip, canonical idempotence, checked range conversion, exact arithmetic, stable errors and bounded resources.
- ABI principle: numeric value travels through existing typed integer fields; K3 is a source/display representation.

## 8. Publication readiness gates

| Gate | Evidence required |
|---|---|
| Mathematical review | Independent check of definitions, proofs and counterexamples |
| Grammar review | EBNF, strict/normalize profiles, Unicode-negative cases |
| Reaper compiler | K3 token/span/IR tests and type-range tests |
| Pytyliki | C11 conformance and sanitizer/CTest results |
| DAK | evidence that no boot/kernel ABI was changed and config policy values remain bounded |
| OPlague | schema compatibility and precision-preserving telemetry tests |
| VentuSample | frame/MIDI/buffer tests; no measurable DSP-path regression because K3 stays outside sample loops |
| Cross-repo | same corpus hash and CI evidence for all participating repositories |
| Manuscript | results section filled only with measured data; novelty claims independently checked |

## 9. Inspected repository sources

- Pytyliki: <https://github.com/Ivan-VHS/Pytyliki/blob/main/README.md>, `docs/BENCHMARK_STATISTICS.md`, `docs/EMBEDDED_C.md`, `project-contract.json`.
- Reaper: <https://github.com/Ivan-VHS/Reaper/blob/main/README.md>, `LANGUAGE.md`, `docs/ARCHITECTURE.md`, `docs/HARDWARE_LANGUAGE.md`.
- DAK: <https://github.com/Ivan-VHS/DAK/blob/main/README.md>, `docs/ARCHITECTURE.md`, `docs/X86_64_EXCEPTION_HANDLING.md`.
- OPlague: <https://github.com/Ivan-VHS/OPlague/blob/main/README.md>, `docs/ORTHOGONAL_METRIC_DIAGNOSTICS.md`.
- VentuSample: <https://github.com/Ivan-VHS/VentuSample/blob/main/README.md>, `docs/QUANTUM_AUDIO_ENGINE.md`, `docs/MIDI_AND_RESAMPLING.md`, `docs/OFFLINE_SPECTRUM_ANALYSIS.md`.