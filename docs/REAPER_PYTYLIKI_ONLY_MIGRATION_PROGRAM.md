# Reaper + Pytyliki-only ecosystem migration program

**Program ID:** `RPR-PYT-MIGRATION-2026`  
**Baseline date:** 2026-11-29  
**Status:** Stage 0 charter; implementation migration is not complete.  
**Scope:** `Ivan-VHS/Reaper`, `Ivan-VHS/Pytyliki`, `Ivan-VHS/DAK`, `Ivan-VHS/OPlague`, `Ivan-VHS/VentuSample`, and the computational-support layer of `Ivan-VHS/Kaskad`.

## 1. Outcome

Move executable product, domain, test and tooling logic in the six-repository ecosystem to **Reaper** and **Pytyliki**, with no third application-language stack.

- **Reaper (`.rpr`)** owns application/domain logic, policies, orchestration, typed contracts, deterministic workflows, user-space services and mathematical expression layers.
- **Pytyliki** owns native systems work: processor and device primitives, memory and resource operations, DSP/compute kernels, bounded native interfaces, and target-specific code. The existing Pytyliki repository currently implements its native core and ABI in C11; that is the current bootstrap implementation of the Pytyliki native layer, not permission to add separate C/C++ application subsystems across the ecosystem.
- Where a feature needs both, its Reaper contract and Pytyliki native implementation are separate, versioned and tested through an explicit ABI. Neither side silently duplicates the other's implementation.

**Language rule:** new executable product logic and tests must be authored in Reaper or Pytyliki. Python, Rust, C++, JavaScript/TypeScript, Lua, Java, Go, PowerShell, shell-script programs and other third-language implementations are not accepted as permanent product/runtime dependencies. Existing code is removed only after its Reaper/Pytyliki replacement has equivalent tests and observable behavior.

Markdown, LaTeX, BibTeX, JSON schemas/data, YAML workflow configuration, TOML metadata, images and other non-executable documentation/configuration artifacts are not treated as competing application languages. A workflow may use GitHub Actions and declarative YAML; executable validation logic must move into Reaper/Pytyliki rather than grow new scripts in a third language.

## 2. Non-negotiable migration rules

1. Do not rename an extension and call that a port. Each replacement must compile/execute in its target toolchain and preserve documented behavior.
2. Keep current implementations as compatibility references only while parity is being established. Mark them `bootstrap`, `compatibility` or `deprecated`; do not present them as the target architecture.
3. Reaper's current Python reference runtime and partial C17 native track are migration sources, not the final runtime. The target is a self-hosting Reaper frontend/runtime with native execution supplied by the Reaper/Pytyliki toolchain.
4. Pytyliki remains the owner of native hardware and compute behavior. Do not move live hardware access into Reaper policy code or add implicit privilege, driver installation, firmware writes, hidden network behavior or automatic tool installation.
5. Preserve versioned ABIs, DABI64, source spans, canonical IR, deterministic replay, explicit effects, bounded resource use and read-only-by-default boundaries.
6. Tests move with behavior. Every migrated module needs positive, negative, boundary, error-path and deterministic replay coverage before its old implementation is retired.
7. Preserve product ownership and avoid source duplication. Cross-repository changes must update the canonical owner, consumer adapters, versioned contracts, tests, docs and CI in dependency order.
8. Do not force a software-product architecture onto Kaskad. Its mathematics, proofs, theory files, scientific notation, citations and documentation remain authoritative and language-neutral. Only its optional executable computation/validation tools are in scope.
9. Preserve licenses, author notices, upstream attribution, data provenance and existing safety restrictions. A migration does not authorize copying third-party code into Reaper or Pytyliki.
10. Keep `main` protected. No direct writes to `main`, no force-push, no bypass of required reviews or checks.

## 3. Baseline inventory

The following counts come from recursive Git tree snapshots of each repository's `main` branch on 2026-11-29. They are extension counts, not a semantic audit or a claim about lines of executable code.

| Repository | Observed source extensions / counts | Migration note |
|---|---|---|
| `Reaper` | 174 `.py`, 38 `.c`, 18 `.h`, 57 `.rpr` | Python reference runtime; partial native C17 compiler; Reaper source and self-host frontend already exist |
| `Pytyliki` | 110 `.c`, 54 `.h`, 92 `.py`, 5 `.rpr` | C11 native processor core/ABI; Python supplementary validation tools; Reaper policy examples |
| `DAK` | 79 `.rpr`, 53 `.py`, 11 `.c`, 10 `.mjs`, plus JS/HTML/SQL and native boot sources | Reaper policy coverage is substantial; boot/kernel, CLI, tooling and UI still contain non-target implementations |
| `OPlague` | 117 `.py`, 2 `.rs`, 2 `.rpr` | Python workbench and Rust diagnostics-ABI consumer must migrate to Reaper/Pytyliki |
| `VentuSample` | 50 `.py`, 36 `.cpp`, 20 `.hpp`, 12 `.c`, 3 `.lua` | C++ audio/UI engine and Python/Lua supporting tools require staged Reaper/Pytyliki ownership |
| `Kaskad` | 10 `.py`, 10 `.mjs`, 133 `.md` | Mathematical documentation is out of scope; only optional computational tools are migrated |

Repository contracts and current READMEs remain the source of truth for what is implemented today. This inventory does not silently change those maturity claims.

## 4. Dependency-ordered 50-PR register

Each row is one separately reviewable PR. The current charter PR is `MIG-01`; the remaining rows are the planned sequence. PR numbers are assigned by GitHub when each branch is opened.

### Stage 0 — ownership, inventories and migration contracts (MIG-01–MIG-07)

| ID | Repository | PR scope | Depends on |
|---|---|---|---|
| MIG-01 | DAK | Publish this ecosystem migration charter and the canonical 50-PR dependency register | — |
| MIG-02 | Reaper | Define Reaper's final role, source ownership, self-hosting milestones and retirement policy for Python/C17 bootstrap code | MIG-01 |
| MIG-03 | Pytyliki | Define Pytyliki's native-language/toolchain role, ABI ownership and the boundary between its native core and Reaper policies | MIG-01 |
| MIG-04 | DAK | Produce a file-level inventory of boot, kernel, services, desktop, apps, CLI, tests and scripts; map every executable component to Reaper or Pytyliki | MIG-01 |
| MIG-05 | OPlague | Add a component inventory and target ownership map for inspectors, PnP, telemetry, reports, UI, tests and Rust/Python removal | MIG-01, MIG-03 |
| MIG-06 | VentuSample | Add a component inventory and target ownership map for DSP, real-time audio, plugins, UI, MIDI, presets, tests and C++/Python/Lua removal | MIG-01, MIG-03 |
| MIG-07 | Kaskad | Define the narrow computational-tool migration boundary while preserving the mathematical corpus and epistemic/proof rules unchanged | MIG-01 |

### Stage 1 — self-hosting Reaper and native Pytyliki toolchain (MIG-08–MIG-21)

| ID | Repository | PR scope | Depends on |
|---|---|---|---|
| MIG-08 | Reaper | Complete Reaper-authored bootstrap lexer with byte-accurate spans, Unicode rules and golden token vectors | MIG-02 |
| MIG-09 | Reaper | Complete the Reaper-authored parser/AST, precedence, recovery and diagnostics path | MIG-08 |
| MIG-10 | Reaper | Make canonical typed IR, `Span`, `SourceMap` and source-preserving transforms native Reaper components | MIG-09 |
| MIG-11 | Reaper | Move bytecode format, verifier and VM semantics into the Reaper/Pytyliki target toolchain | MIG-10, MIG-03 |
| MIG-12 | Reaper | Migrate runtime, effects, resources, modules and standard-library contracts into Reaper source | MIG-11 |
| MIG-13 | Reaper | Migrate CLI, REPL, formatter, LSP/DAP and debugger behavior to Reaper/Pytyliki implementations | MIG-12 |
| MIG-14 | Reaper | Replace the standalone C17 compiler/backend track with the qualified Pytyliki native backend and DABI64 integration | MIG-10, MIG-11, MIG-03 |
| MIG-15 | Reaper | Establish differential parity gates, self-hosting build, Reaper/Pytyliki-only tests and retirement of Python runtime/tooling | MIG-08–MIG-14 |
| MIG-16 | Pytyliki | Consolidate the source grammar/frontend registry and stable source/AST contract for Pytyliki-native modules | MIG-03 |
| MIG-17 | Pytyliki | Consolidate typed hardware IR, dimensions, memory regions, effects and source provenance | MIG-16 |
| MIG-18 | Pytyliki | Qualify the native compiler/backend, object format, DABI64 ABI and reproducible host/target builds | MIG-17 |
| MIG-19 | Pytyliki | Migrate MMIO, DMA, IRQ, processor topology and capability-gated hardware primitives behind the native API | MIG-18 |
| MIG-20 | Pytyliki | Consolidate bounded memory, numerical, DSP and compute libraries with deterministic replay and reference vectors | MIG-18 |
| MIG-21 | Pytyliki | Move remaining product/test tooling to Reaper/Pytyliki and retire Python helpers after native parity | MIG-16–MIG-20 |

### Stage 2 — DAK OS and application stack (MIG-22–MIG-32)

| ID | Repository | PR scope | Depends on |
|---|---|---|---|
| MIG-22 | DAK | Port boot contracts, boot-info validation and loader handoff to the Pytyliki native path with Reaper policy fixtures | MIG-04, MIG-18 |
| MIG-23 | DAK | Port physical/virtual memory, page tables, allocator and memory-map validation to Pytyliki | MIG-22 |
| MIG-24 | DAK | Port process, thread, scheduler, interrupt and timing primitives to Pytyliki; keep policy contracts in Reaper | MIG-23, MIG-19 |
| MIG-25 | DAK | Complete DABI64, syscall, IPC and service dispatch with Reaper policy and Pytyliki native enforcement | MIG-24, MIG-14 |
| MIG-26 | DAK | Port VFS, filesystem, journal, storage and local-first persistence implementation to Reaper/Pytyliki | MIG-25 |
| MIG-27 | DAK | Port network stack, sockets, DNS and transport services with explicit Reaper effects and Pytyliki backends | MIG-25 |
| MIG-28 | DAK | Port driver orchestration, MMIO/DMA, device graph and hardware capabilities to Pytyliki; Reaper owns admission policy | MIG-19, MIG-25 |
| MIG-29 | DAK | Implement the native compositor, display, input, windows and accessibility bridge on the approved Reaper/Pytyliki path | MIG-25, MIG-28 |
| MIG-30 | DAK | Port Mora shell, Jora, launcher, settings and first-party app logic to Reaper with Pytyliki native services | MIG-29 |
| MIG-31 | DAK | Port capability broker, sandbox policy and BAV defensive services to Reaper/Pytyliki without adding external language runtimes | MIG-25, MIG-30 |
| MIG-32 | DAK | Replace Python/JS/HTML executable tooling and host prototypes; make build, tests and release consume only Reaper/Pytyliki artifacts | MIG-22–MIG-31 |

### Stage 3 — OPlague (MIG-33–MIG-39)

| ID | Repository | PR scope | Depends on |
|---|---|---|---|
| MIG-33 | OPlague | Port INF, ZIP, UDRV and bounded package inspection core to Reaper/Pytyliki | MIG-05, MIG-18 |
| MIG-34 | OPlague | Port Windows PnP and hardware-evidence collection through the Pytyliki read-only native boundary | MIG-19, MIG-33 |
| MIG-35 | OPlague | Port normalized snapshots, provenance, hashing, report envelopes and deterministic batch pipelines | MIG-33, MIG-34 |
| MIG-36 | OPlague | Port device graph, exact-ID candidate analysis, metrics and comparison policy to Reaper with Pytyliki compute kernels | MIG-17, MIG-20, MIG-35 |
| MIG-37 | OPlague | Port workbench UI, local workflows and Reaper/Pytyliki federation adapters | MIG-32, MIG-35, MIG-36 |
| MIG-38 | OPlague | Replace Rust ABI consumer and Python modules/tests with versioned Pytyliki ABI plus Reaper conformance fixtures | MIG-14, MIG-33–MIG-37 |
| MIG-39 | OPlague | Remove obsolete third-language sources/dependencies and qualify the Reaper/Pytyliki-only release pipeline | MIG-33–MIG-38 |

### Stage 4 — VentuSample (MIG-40–MIG-45)

| ID | Repository | PR scope | Depends on |
|---|---|---|---|
| MIG-40 | VentuSample | Port scalar/vector DSP primitives, filters, resampling and numerical kernels to Pytyliki | MIG-06, MIG-20 |
| MIG-41 | VentuSample | Port audio graph, scheduling, buffers, real-time safety and render engine to Reaper/Pytyliki | MIG-40, MIG-18 |
| MIG-42 | VentuSample | Port plugin lifecycle, host adapters and extension contracts without a separate C++ implementation | MIG-41, MIG-14 |
| MIG-43 | VentuSample | Port WAV/MIDI/sample/preset parsing, serialization and validation to Reaper/Pytyliki | MIG-40, MIG-41 |
| MIG-44 | VentuSample | Port UI behavior, automation, controls, localization and accessibility to the Reaper/Pytyliki desktop path | MIG-29, MIG-41 |
| MIG-45 | VentuSample | Replace Python/Lua/C++ tests and support tools; remove obsolete language dependencies after audio regression parity | MIG-40–MIG-44 |

### Stage 5 — Kaskad computational support only (MIG-46–MIG-48)

| ID | Repository | PR scope | Depends on |
|---|---|---|---|
| MIG-46 | Kaskad | Port optional symbolic/exact arithmetic helpers to Reaper without changing definitions, axioms, claims or proofs | MIG-07, MIG-12 |
| MIG-47 | Kaskad | Port bounded finite verification/reference-vector computation to Pytyliki with reproducibility metadata | MIG-07, MIG-20 |
| MIG-48 | Kaskad | Replace only optional Python/MJS validators and generators; preserve Markdown/LaTeX/BibTeX scientific source unchanged | MIG-46, MIG-47 |

### Stage 6 — ecosystem closure (MIG-49–MIG-50)

| ID | Repository | PR scope | Depends on |
|---|---|---|---|
| MIG-49 | DAK + Reaper + Pytyliki + OPlague + VentuSample + Kaskad | Run cross-repository ABI/IR/schema tests, pin compatible commits, validate the complete dependency graph and verify ownership boundaries | MIG-15, MIG-21, MIG-32, MIG-39, MIG-45, MIG-48 |
| MIG-50 | All six repositories | Final executable-source inventory, remove retired third-language code and dependencies, publish reproducible artifacts and lock the Reaper/Pytyliki-only policy | MIG-49 |

## 5. Merge and auto-merge policy

- Every implementation slice is a separate PR with one bounded responsibility and an explicit dependency list.
- Open PRs from the dependency branch only after the prerequisite PR is merged, or clearly mark the PR as stacked and keep it draft until the base is available.
- Enable GitHub auto-merge only when the PR is non-draft, mergeable, has no unresolved review threads, and all required CI checks and approvals are configured. Auto-merge must wait for GitHub's required gates; do not use immediate merge as a substitute.
- Use squash merge in dependency order. A PR's merge must not be used to bypass a failed check, review, branch rule or unresolved dependency.
- Stop the next batch when a required check fails, a public ABI/schema changes incompatibly, a migration loses parity, or an affected repository cannot build from the pinned sources. Fix or revert the failing slice before continuing.
- For code migrations, the PR body must report exact build/test commands and results. If a local build was not run, say so; CI must prove the result before auto-merge can complete.
- Do not bulk-enable auto-merge on old unrelated PRs. Existing open PRs are reviewed individually for scope, dependency and CI evidence before they can be part of this program.

## 6. Completion criteria

The program is complete only when:

- Reaper builds and tests itself without Python as its runtime or test runner.
- Pytyliki owns the native compilation/runtime boundary and the versioned hardware/compute ABI.
- DAK, OPlague and VentuSample product logic and tests run from Reaper/Pytyliki artifacts, with no third-language runtime dependency.
- Kaskad retains its mathematical identity, proofs, sources and documentation; only optional computational tools use Reaper/Pytyliki.
- All versioned interfaces have compatibility tests, golden vectors and explicit ownership; cross-repo pins resolve to merged commits.
- Every removed implementation has parity evidence, and every remaining executable file is accounted for as Reaper or Pytyliki.
- All PRs are merged in dependency order with required checks and review gates; no unsupported completion or security claims are made.

**Current truthful state:** this document establishes the migration target and PR sequence. It does not claim that any of the 50 implementation slices, the Reaper self-hosting target, or the cross-repository language removal has already been delivered.