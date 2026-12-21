# Backend Engineering Standard

**Version:** 1.1  
**Owner:** Ivan-VHS  
**Applies to:** backend services, operating-system services, runtimes, compilers, native cores, device adapters, local processing pipelines and their storage boundaries.

## 1. Purpose and interpretation

This standard turns extensibility, completeness, full functionality, scalability, modularity, integrity, flexibility, adaptability, universality, compatibility, configurability, evolvability, interoperability, resilience, maturity and self-sufficiency into reviewable engineering properties.

These are **quality goals, not blanket implementation claims**. A repository is not "fully functional" merely because the profile, documentation or CI validator exists. Every capability must be assessed against the actual product boundary and supported by source code, focused tests and operational evidence.

The word *backend* includes the internal service/core behind an application. It does not require every project to become a network server. Do not introduce a database, message broker, cluster, always-on daemon, remote control plane or privileged host service without a product requirement and a separate threat/performance review.

## 2. System model and boundaries

Use an explicit flow appropriate to the product:

`transport / host adapter → boundary validation → application use case → domain rules → storage or external adapter`

- Transport code handles protocol framing, authentication, request decoding, deadlines and response mapping. It does not own business rules.
- Domain logic consumes typed values and explicit capabilities. It does not depend on HTTP, SQL, UI widgets, OS handles or hidden global state.
- Storage and device access stay behind narrow interfaces with explicit ownership and failure contracts.
- Modules expose stable interfaces. Internal implementation details remain private.
- Cross-module changes are versioned and reviewed as contract changes, not silently propagated through shared mutable state.

A local CLI, stdio LSP/DAP, offline audio engine or read-only hardware inspector can use file, process, IPC or device adapters without pretending to be a hosted service.

### 2.1 Deterministic domain core and explicit effects

- Keep domain decisions independent of transport, persistence, UI and platform adapters. Use pure functions for rules that can be expressed as input-to-output transformations; do not force artificial purity on operations that inherently own state or effects.
- Pass wall-clock time, random sources, environment snapshots, caller identity and other nondeterministic inputs through explicit interfaces or values at the boundary. Do not read ambient time, randomness or process environment from deterministic domain rules.
- Define the required determinism level for each subsystem: exact output, stable ordering, fixed-seed reproducibility or documented numeric tolerance. Floating-point DSP, target-specific SIMD and cross-platform rendering must state their numeric model rather than promise bit-identical output without evidence.
- Keep side effects in narrow adapters with explicit capabilities, resource limits, cancellation and failure semantics. The domain core must not acquire hidden network, filesystem, process, device or database authority.

### 2.2 Semantic ownership and typed domain values

- Give each domain concept one authoritative semantic owner. Share a type only when its identity, invariants and lifecycle truly match; similarly named concepts in different products may remain separate.
- Use strong value types for identifiers, money, units, ranges, versions and other values whose invariants prevent meaningful classes of mistakes. Do not add wrapper types that merely rename primitives without enforcing a rule.
- Keep domain entities, value objects, transport DTOs, persistence records and compiler IR nodes distinct. Convert them at explicit boundaries; do not make storage or wire layout the accidental definition of domain semantics.
- Shared libraries should contain only genuinely shared contracts or mechanisms. Project-specific policy and algorithms remain in their owning project.

## 3. Contracts, validation and idempotency

Every public boundary defines input and output types, required fields, units, valid ranges, maximum lengths, error codes and compatibility rules. Version serialized formats and protocol envelopes. Reject unknown or malformed data deliberately; do not silently coerce security-sensitive values.

Validate at the trust boundary and repeat critical invariants at the owning domain or storage boundary. Use parameterized database operations and safe parsers. File and archive processing must constrain size, nesting, entry count, decompressed size and path resolution.

Operations that may be retried or submitted twice must define idempotency. Use a caller-supplied operation key or an optimistic generation/version check where appropriate. Repeating a successful request must not create duplicate records, apply a migration twice or corrupt state. Do not add idempotency machinery to pure operations that cannot mutate state.

Configuration, ports, limits and feature flags belong in typed configuration. Secrets belong in an approved secret store or protected host configuration, never in source control, example fixtures, command output or logs.

### 3.1 Canonical schema ownership and evolution

- Maintain one canonical schema source for each persistent or cross-project contract, with a named owner, stable identifier and explicit version. The owning producer repository is the default authority unless the federation registry assigns another owner.
- Generate validators and language bindings from the canonical schema where practical. A consumer-side copy is a generated or pinned mirror, not an independently edited competing definition; verify mirrors against the owner revision.
- Keep domain types separate from wire schemas. Schema changes must not silently redefine business rules or compiler semantics.
- Treat additive, optional changes as backward-compatible only when existing consumers demonstrably continue to validate and behave correctly. Breaking field meaning, required fields, encoding or invariants requires a new major contract version and an explicit migration/rejection path.
- Maintain producer/consumer compatibility fixtures for every supported version. Reject unknown major versions and malformed or ambiguous values explicitly.

## 4. Low-level I/O and transport

Choose the I/O model from the target platforms and measured workload:

- Use a bounded event-driven non-blocking loop for many concurrent sockets or descriptors when the target supports it. Relevant platform mechanisms include `epoll`, `kqueue`, `IOCP` and `io_uring`; they are alternatives, not a requirement to implement all of them.
- Use bounded worker pools for blocking filesystem, database, device or legacy API calls.
- Isolate CPU-heavy jobs from latency-sensitive event loops and real-time audio or UI paths.
- Define framing, maximum payload, partial-read/write handling, cancellation, deadlines and ownership for every stream.
- Reuse connections or handles only when the lifetime and thread-safety rules are explicit. Close descriptors and release handles on success, cancellation and every error path.
- Stream large results in bounded chunks or pages. Do not load unbounded files, exports or result sets into memory.

A process-local adapter or offline file pipeline should use the same bounded-I/O discipline without exposing an unnecessary network listener.

## 5. Concurrency, scheduling and backpressure

All work queues, worker counts, outstanding requests and per-client workloads need explicit limits. Define scheduling priority, cancellation and shutdown behavior. Do not spawn an unbounded thread or task per request.

Never block an event loop, UI thread or real-time DSP callback on slow I/O, an unbounded lock or a long computation. Use ownership transfer, immutable messages or narrowly scoped synchronization. Shared state must have a documented concurrency model.

When capacity is reached, apply backpressure or reject work with a clear, recoverable result. A bounded queue is preferable to silently growing memory use. Load tests should cover saturation, cancellation, contention and recovery where concurrency is part of the product.

## 6. Memory and resource lifetime

Every allocation, buffer, handle, file descriptor, lock, timer, connection and worker has an identifiable owner and end of lifetime.

- In C/C++, prefer RAII and explicit ownership; use smart pointers, spans or bounded views where suitable. Raw pointers must not outlive their owner.
- In systems code, document allocator/arena ownership, alignment, maximum capacity and reset rules.
- In managed runtimes, bound parsed structures, recursion, caches, queues and retained snapshots.
- Validate sizes before allocation and guard integer arithmetic against overflow.
- Release resources on all return, exception, timeout, cancellation and shutdown paths.
- Clear secrets from memory when the threat model requires it; do not promise perfect zeroization without a verified implementation.

## 7. Data integrity and transactions

Treat the data store as a final integrity boundary. Use schema constraints, unique keys, foreign keys and transactions for related changes. Make the transaction's commit point explicit.

For concurrent updates, use locks or optimistic versions/generations and return a recognizable conflict instead of overwriting newer state. Migrations are versioned, monotonic where possible, backed up and paired with compatibility and rollback tests.

Normalize wall-clock timestamps to UTC for interchange. Use a monotonic clock for elapsed time, deadlines and timeout accounting. Keep analytical work out of latency-sensitive transactions. Backups count as a safety feature only after restoration has been tested.
### 7.1 Audit history and event-driven state

- Use append-only audit records for security-sensitive, administrative, billing, quota, deployment and other state transitions where accountability or incident reconstruction is required. Record stable actor/tenant/object/operation identifiers, schema version, outcome, correlation/idempotency identifiers and appropriate time provenance without copying secrets or unnecessary personal data.
- Adopt event sourcing only when the product needs authoritative event history, replay or reconstruction of past state. It is not the default persistence model for every service or local application.
- When events are authoritative, define ordering, duplicate delivery, schema evolution, retention, replay limits and atomic relationship between state changes and event publication. Materialized views and snapshots must be rebuildable or independently reconciled against the event stream.
- Keep an audit log distinct from a complete event-sourced domain model. A log entry is evidence of an operation, not automatically a command to replay it.


## 8. Failure handling and lifecycle

Assume external processes, storage, devices and networks can fail or disappear. Every blocking call has a deadline or cancellation path. Retries are finite and are permitted only when the operation is safe to repeat or has an idempotency key; use exponential backoff and jitter to avoid synchronized retry storms.

Use a circuit breaker only for a real dependency failure mode and define its threshold, observation window, cooldown and recovery behavior. Document safe degraded behavior. Do not hide integrity errors or widen permissions after a failure.

Long-running services should stop accepting new work, drain or cancel active work according to policy, flush durable state and release resources during graceful shutdown. Provide liveness and readiness separately when a service is actually supervised or load-balanced. Local tools should expose clear exit statuses and leave user data recoverable.

## 9. Security and privacy

Apply least privilege to processes, tokens, adapters and data access. Authenticate callers where a trust boundary exists and authorize each operation against the specific object and action; do not rely on an object's identifier alone. Protect against IDOR, injection, path traversal, unsafe deserialization and confused-deputy behavior.

Use TLS for network links that cross an untrusted boundary. Store passwords with a purpose-built, salted password-hashing scheme; verify signatures and trust chains rather than treating a hash as authorship proof. Rate-limit exposed interfaces. Redact credentials, tokens, personal data and device identifiers from logs and reports unless explicitly required and protected.

A local-only product should document that boundary and avoid adding outbound telemetry or remote control by default.

## 10. Observability and diagnostics

Operational paths should emit structured events with a correlation or operation ID where applicable. Record failure category, stage and safe diagnostic context; never log secrets or entire untrusted payloads by default.

For services and measurable processing pipelines, collect relevant latency distributions (`p50`, `p95`, `p99`), error rates, queue depth, CPU, memory and disk/network I/O. Metrics need units, sampling rules and cardinality limits. Use tracing when work crosses meaningful subsystem boundaries. Alerts should indicate user impact and a concrete action.

A local application may use bounded logs, diagnostic reports and reproducible benchmark outputs rather than distributed tracing.

## 11. Capacity, scaling and degradation

Measure before optimizing. Record workload shape, input size, hardware, environment and repeatability conditions. Define resource budgets and performance baselines for hot paths. Use batching, indexes, streaming and caching only with measurable benefit and explicit invalidation/expiry rules.

Keep horizontally scalable service state recoverable and outside a single process when the product actually requires multiple instances. Do not claim horizontal scalability from modular code alone. Under overload, shed optional work and return honest statuses such as `429` or `503` on applicable service interfaces; local applications should report a bounded, actionable resource error instead.
### 11.1 Cache ownership and invalidation

- Introduce a cache only after measurement identifies a meaningful repeated cost. Prefer caching derived, reproducible results over mutable authoritative state.
- Define deterministic cache keys from the complete semantic inputs, relevant contract/schema version, target profile and algorithm revision. Exclude secrets and unstable process-local addresses.
- Choose and document invalidation, expiry and capacity rules. Domain events or monotonic generation/version changes should invalidate affected entries when correctness depends on state changes; TTL is a bound, not a substitute for a consistency model.
- Cache misses and cache failures must fall back to the authoritative source or return a clear bounded error. A cache must never become an undocumented second source of truth.


## 12. Configuration, extensibility and integration

Prefer narrow versioned interfaces, explicit dependency injection and capability-based adapters. Extensions must declare their contract, permissions, lifecycle and compatibility range. Discovery must not imply execution; loading untrusted plugins or drivers requires a separate sandbox and supply-chain review.

Configuration is validated at startup and on update. Invalid critical configuration fails clearly before the component accepts work. Changes are atomic or staged when partial application would leave inconsistent state. Preserve backward compatibility or provide a migration path for persisted formats and public interfaces.

### 12.1 Dependency and build reproducibility

- Keep dependency direction acyclic and machine-checkable. Cross-project dependencies belong in the federation registry or an equivalent authoritative graph; reject unknown nodes, cycles, floating source revisions and undeclared optional dependencies.
- Pin compiler/toolchain and dependency versions using the repository's existing package manager and lockfile mechanism. Reuse the established build system rather than imposing one universal orchestrator on repositories with different native stacks.
- Make generated code and schemas reproducible from pinned inputs. Keep generated outputs distinguishable from their canonical source and verify drift in CI.
- A federated workspace or monorepo is an organizational choice, not a quality property. Preserve independent release/build boundaries when they reduce coupling and retain a clear contract graph across repositories.

## 13. Verification and delivery

A change is complete only when it includes the implementation, boundary tests, failure-path tests, documentation and any required migration. Tests should cover malformed input, size limits, timeouts, cancellation, duplicate operations, conflicts, rollback, resource cleanup and permission failures where applicable.

Use reproducible builds, pinned dependencies, provenance and software-bill-of-materials evidence for releases. CI must validate the machine-readable profile and its negative cases. The profile validator checks declarations and referenced paths; it does **not** prove runtime behavior or production readiness.

Every repository change is delivered as a separate pull request. Review the diff, run relevant checks, inspect CI results and merge sequentially into `main`. Never bypass a failing required check or represent an unavailable check as passed.

## 14. Evidence and maturity states

Each repository maintains `.architecture/backend-engineering.v1.json`:

| Status | Meaning |
|---|---|
| `implemented` | The exact control exists and has focused verification evidence. |
| `partial` | Some behavior exists; evidence and remaining limitations are recorded. |
| `planned` | Accepted work with no implementation claim. |
| `not_applicable` | Outside the product boundary, with a reason. |
| `not_assessed` | Evidence is insufficient to make a reliable claim. |

Use the narrowest truthful status. A design note, catalog entry, proposed API or passing profile validator is not evidence that an underlying runtime feature exists. Update the profile in the same pull request as the owning implementation. The included validator checks the profile shape, safe repository-relative paths, evidence references and status rules; product tests remain authoritative for behavior.

## 15. Review acceptance checklist

- [ ] Boundaries, ownership and public contracts are explicit.

- [ ] Deterministic domain rules receive time, randomness and environment through explicit inputs or ports.
- [ ] Semantic types and schemas have one authoritative owner and tested compatibility rules.
- [ ] Inputs, sizes, arithmetic, deadlines and resource budgets are bounded.
- [ ] Blocking work cannot stall latency-sensitive paths.
- [ ] State changes are transactional or have a documented recovery path.
- [ ] Retry, concurrency and backpressure policies are finite and testable.
- [ ] Privileges, secrets and sensitive diagnostics are controlled.
- [ ] Failure, cancellation, shutdown and cleanup paths are tested.
- [ ] Measurements and maturity claims match the implementation.
- [ ] Event sourcing, audit history and caches are used only with explicit ownership, lifecycle and invalidation semantics.
- [ ] The repository profile and CI gate are updated and pass.
- [ ] The PR is reviewed and merged only after its checks are verified.

Project author/developer: **Ivan-VHS**. Preserve the authorship, contributions and license notices of existing contributors and dependencies.


## Project validation

Validation is implemented per repository rather than by this shared specification. Current validator entry points are maintained by [Pytyliki](https://github.com/Ivan-VHS/Pytyliki/tree/main/tools) and [OPlague](https://github.com/Ivan-VHS/OPlague/tree/main/tools). Each project's CI remains responsible for its own runtime, platform and integration tests.
