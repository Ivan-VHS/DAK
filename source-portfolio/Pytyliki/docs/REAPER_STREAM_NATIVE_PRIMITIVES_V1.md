# Reaper Stream Processing — нативные примитивы Pytyliki v1

**Contract ID:** `pytyliki.reaper.stream-primitives.target.v1`  
**Status:** `specified` — целевой нативный контракт; специализированный stream runtime не заявлен как реализованный  
**Language authority:** Reaper  
**Native implementation owner:** Pytyliki  
**Primary implementation substrate:** C11  
**Date:** 2026-12-02

## 1. Назначение

Документ описывает нативную сторону профиля Reaper Stream Processing: ограниченные операции над буферами, измерения, merge, integrity digest, нормализацию, snapshot, безопасное чтение, численные ядра, проверку устойчивости и проекцию. Reaper остаётся владельцем grammar, семантики, типизации, графа потока и решений о ветвлении.

Pytyliki не получает второй parser для `.rpr`, не переопределяет символические триплеты и не принимает решения о смысле программы. Он получает типизированный request, прошедший Reaper validation, и предоставляет только функции, заявленные в собственном feature matrix.

## 2. Текущая база и пределы

Pytyliki сейчас является C11 processor-systems workstation. В репозитории есть read-only processor discovery и проверки usable ISA; bounded CPU/memory workloads; bounded memory arena/pool primitives; численные vector/distance/geometry/quadratic-form операции; versioned C ABI с caller-owned buffers; отдельное diagnostics ABI extension; fake/test-backed low-level hardware contracts.

Эти части — потенциальная база для будущих stream primitives, но они не равнозначны готовому Stream Processing runtime. Atomic functions не образуют scheduler или barrier. Memory arena не является snapshot/transaction engine. Численная quadratic-form API не доказывает условия Ляпунова сама по себе. Fake MMIO backend не является физическим device backend.

Существующий `pytyliki.c-abi.v1` не меняется этой спецификацией. Диагностическое расширение имеет собственную версию. Reaper DABI64 Desktop Host также остаётся отдельной wire boundary. Новый stream/native execution API, если будет реализован, получает собственную версию, layout и acceptance tests.

## 3. Ownership и данные

Reaper передаёт flow ID и cycle ID; target profile; версию stream descriptor; типизированные порты и counts; входные данные или caller-owned buffers; единицы, workload ID, provider identity и sample count; bounds и normalize policy; candidate dynamics/Lyapunov specification; matrices, dimensions и numeric tolerance; capabilities и resource budgets; source identity/span mapping при необходимости native diagnostic.

Pytyliki проверяет размер, version, nullability, alignment, overflow, target capability и resource budget. Он возвращает typed status, caller-owned outputs, diagnostic record и resource counters. Он не удерживает borrowed pointer после синхронного вызова.

## 4. Стадии и границы реализации

| Stage | Candidate native work | Reusable existing area | Status of stream stage |
|---|---|---|---|
| `split_sync` | Разделение bounded range, sequence mapping, позже — синхронизация worker group | Fixed-capacity data and atomic primitives | `specified`; barrier/scheduler не подтверждены |
| `window_reduce` | Bounded reduction, index/range checks, unit-preserving metric | Metrics and bounded workloads | Требуется отдельный stream API |
| `merge_hash_normalize` | Deterministic merge, canonical digest, checked affine/clamp/reject mapping | Numerical primitives | Требуются canonical serialization и digest policy |
| `invariant_guard_reset` | Проверка переданных invariant values и bounded local state reset | Result/diagnostic patterns | Нужна новая domain-specific API |
| `snapshot_isolate` | Caller-owned snapshot buffer, generation/lease validation | Memory primitives and ownership contracts | Transaction semantics отсутствует как общая функция |
| `safe_read_fallback` | Checked view/offset access и typed fallback | Typed memory views/slices | Нужно определить handles/regions API |
| `bind_scoped_state` | Не native language parser; проверка lifetime/ownership descriptor | Caller-owned buffer ABI | Scope semantics принадлежит Reaper |
| `lyapunov_check` | Численная оценка V, delta V, matrix conditions, residuals | Vector and quadratic-form metrics | Требуется отдельный математический kernel и evidence policy |
| `weighted_projection` | Weighted Gram matrix, solve, projection, residual | Geometry/quadratic-form kernels | Нужен отдельный API и numerical corpus |
| `output_gate_modular_map` | Checked predicate result and modular arithmetic | Scalar/vector primitives | Нужно разделить boolean gate и numeric transform |

Ни одна строка таблицы не означает, что stream stage уже экспортируется как публичная функция Pytyliki. Reuse допускается только после проверки конкретной signature и status в source/tests.

## 5. C11 ABI требования

Будущий native interface использует versioned fixed-width records. Каждый request/response проверяется на `struct_size`, ABI version, target ID, schema/profile ID, dimensions/counts, true buffer capacity, alignment, null pointer/size pairing, arithmetic overflow, unknown flags/reserved fields, capability mask и resource budget.

Caller владеет входными и выходными буферами. Синхронный callee не удерживает pointer после возврата. Функция не освобождает caller memory. При ошибке output остаётся неизменным либо содержит явно версионированный partial result; поведение фиксируется до реализации.

Для каждого публичного record обязательны compile-time и test assertions на size, alignment и offset каждого поля. C ABI не является serialization format. Для IPC или файла используется отдельный fixed-endian wire schema.

## 6. Численная модель и устойчивость

### 6.1. Дискретная динамика

\[
x_{k+1}=F(x_k,u_k,w_k),
\]

где \(x_k\) — текущее состояние, \(u_k\) — управляющее воздействие, \(w_k\) — ограниченное возмущение. Читается: «Следующее состояние получается применением функции динамики F к текущему состоянию, управлению и возмущению». Pytyliki выполняет численные операции над предоставленной моделью/состояниями, но не считает саму модель достоверной только потому, что она передана на вход.

### 6.2. Критерий Ляпунова

Для кандидатной \(V\) проверяются положительная определённость относительно equilibrium, bounds \(\alpha_1,\alpha_2\), область применимости и приращение:

\[
\Delta V=V(x_{k+1})-V(x_k).
\]

Читается: «Приращение функции V равно её значению на следующем состоянии минус значение на текущем состоянии».

Для строгого условия:

\[
\Delta V\le-\alpha_3(\|x_k-x^\*\|).
\]

Читается: «Приращение V не превосходит отрицательной функции alpha три от расстояния до равновесия».

Для линейного случая \(x_{k+1}=Ax_k\), \(V=x^\mathsf{T}Px\) проверяются:

\[
P=P^\mathsf{T},\quad P\succ0,\quad
Q=-(A^\mathsf{T}PA-P)\succ0.
\]

Читается: «P симметрична и положительно определена; матрица Q, равная отрицанию A транспонированной, умноженной на P и A, минус P, также положительно определена».

Kernel возвращает численные значения, residual, range, tolerance, flags и evidence class. Он не выдаёт формальное доказательство для непрерывной области по конечному набору floating-point samples. Аналитическая проверка матричных условий и численная проверка — отдельные режимы.

### 6.3. Взвешенная проекция

Для \(W\succ0\) и basis matrix U проверяются размеры и rank. При W-ортонормированном U:

\[
\Pi_U=UU^\mathsf{T}W,\qquad x_U=\Pi_Ux.
\]

Читается: «Взвешенный проектор равен U, умноженной на транспонированную U и W; проекция x — результат применения проектора к x».

Если ортонормированность не выполнена, допускается Gram solve:

\[
\Pi_U=U(U^\mathsf{T}WU)^{-1}U^\mathsf{T}W.
\]

Прямое вычисление обратной матрицы не обязательно: предпочтителен устойчивый solve с residual и condition estimate. Потеря точности, плохая обусловленность и NaN не превращаются в успешный результат.

## 7. Hash, normalize и integrity

Digest вычисляется только над canonical byte representation. Request указывает algorithm ID и version. Неопределённая hash функция не допускается. Hash не предоставляет secrecy/authentication. Для аутентификации используется отдельный MAC/signature API с key lifecycle и capability.

Normalization задаёт source unit, destination unit, min/max и policy. При max ≤ min — отказ. Clamp/reject/wrap/affine не взаимозаменяемы. Преобразование сопровождается исходными/конечными единицами и metadata точности.

## 8. Память и восстановление

Memory operation принимает typed view/handle, не произвольный указатель из пользовательской строки. Проверяются region, generation, bounds, alignment, ownership и разрешённый access mode.

Snapshot contract определяет размер, глубину, lifetime, copy-on-write/clone policy, consistency boundary и release. Restore затрагивает только состояние, принадлежащее snapshot transaction. Внешние эффекты не откатываются автоматически. Ошибка reset оставляет fault record и безопасное состояние.

## 9. Синхронизация и параллельность

Нельзя обещать barrier, worker pool или lock-free execution только по наличию C11 atomics. Для параллельной реализации нужны worker lifecycle; maximum workers; создание/завершение группы; barrier participant count; timeout/cancellation; memory-order contract; deadlock policy; worker failure behavior; отсутствие use-after-free для shared buffers.

Пока подсистема не квалифицирована, допускается sequential deterministic adapter, который обрабатывает lane-ы последовательно и сообщает `execution_mode=sequential`. Его нельзя выдавать за parallel speedup.

## 10. Ошибки и диагностика

Native status отделён от diagnostic code. Минимальные категории: invalid ABI/schema; invalid argument/type/dimension; short buffer; bounds/overflow; non-finite input/output; ill-conditioned matrix; unsupported target; denied capability; resource limit; cancellation/timeout; partial output; internal invariant failure.

Diagnostic record указывает node ID, cycle ID, numeric detail, source offset/source length при наличии и bounded message. Диагностический текст не парсится вызывающей стороной. Существующая versioned diagnostics boundary используется только в пределах объявленной совместимости; новое поле требует новой версии.

## 11. Test и verification matrix

Для native primitives обязательны:
1. empty and minimum dimensions;
2. maximum accepted dimension;
3. one beyond maximum;
4. null pointer/zero length;
5. null pointer/non-zero length;
6. short output buffer;
7. misalignment;
8. overflowed offset/count/product;
9. NaN and infinity;
10. singular and ill-conditioned matrix;
11. non-symmetric W;
12. non-positive-definite W/P/Q;
13. non-orthonormal basis;
14. invalid normalization interval;
15. digest algorithm/version mismatch;
16. invalid handle/generation;
17. snapshot truncation/release twice;
18. denied capability;
19. budget exhaustion;
20. cancellation at safe boundaries;
21. timeout at barrier;
22. deterministic repeat;
23. caller output unchanged on failure;
24. sanitizer/CTest evidence on supported toolchains.

Integration tests compare Reaper reference semantics to native operation on exactly the overlapping feature set: output bytes/values, diagnostics, ordering, resource counters and failure state. Unrelated environment-sensitive timings are not semantic truth.

## 12. Delivery gates

- **P0 — contract:** review schema, stage signatures, numeric units and capability model.
- **P1 — reusable kernels:** inspect existing metric/memory APIs and identify exact reusable functions.
- **P2 — new bounded kernels:** implement one native primitive at a time with CTest and ABI checks.
- **P3 — stream adapter:** add canonical graph executor only when Reaper descriptor and error semantics are stable.
- **P4 — parallel adapter:** implement barrier/scheduler only with worker lifecycle and cancellation evidence.
- **P5 — Lyapunov/geometry qualification:** publish analytic reference cases, numeric tolerances and residuals.
- **P6 — cross-repo conformance:** pin Reaper semantic profile and run shared source/expected-result fixtures.
- **P7 — maturity promotion:** update project-contract and feature matrix only after clean-checkout CI and evidence review.

## 13. Explicit exclusions

This contract does not create a Pytyliki source-language parser; does not introduce Rust as an implementation language; does not replace the current C11 codebase with an undocumented C17/Rust layer; does not grant physical MMIO/DMA, device writes, firmware flashing or driver installation; does not claim a ready scheduler/barrier; does not treat a metric kernel as a proof engine; does not treat hash as encryption; and does not change the existing `pytyliki.c-abi.v1` layout.
