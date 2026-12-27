# Pytyliki — evidence ledger, repository snapshots and bounded observation

> Version: 1.0.0  
> Date: 2026-12-02  
> Status: native workstation architecture proposal  
> Core rule: local, read-only, bounded and evidence-first

## 1. Target

Extend the existing C11 processor-systems workstation into a reliable evidence collector for machine and repository state, while preserving its read-only posture. Pytyliki is not a second general-purpose language, package installer, Git mutator or hardware tuning utility.

The existing C11 core remains bootstrap/compatibility material until its Pytyliki-native replacement and parity gates are real. Do not add a new Python or JavaScript implementation path.

## 2. EvidenceFrame

Introduce a versioned record for each observation:

~~~text
EvidenceFrame = (schema, subject, source, observed_at, method,
                 bounds, value, status, provenance)
~~~

Required distinctions:

- **observed:** a value was read from a declared source;
- **derived:** a documented calculation was applied to observations;
- **verified:** a specific invariant was checked;
- **unknown:** no trustworthy value is available;
- **unsupported:** the source or operation is outside this build's declared capability.

Keep missing values absent or explicitly unknown. Never substitute zero for unavailable hardware, metric or file data.

## 3. Repository scanner

The scanner is local and read-only. It inspects an explicitly selected root and produces:

- canonical relative paths and file kinds;
- size and content digest for files within declared limits;
- detected manifests, schemas, workflows and documentation indexes;
- declared source/contract versions;
- dangling local references and duplicate identifiers;
- Git revision only when supplied by a trusted local Git metadata reader;
- a list of skipped paths and reasons.

Reject path traversal, symlink escapes, special files and files exceeding per-file/total byte limits. Do not execute repository scripts, invoke package managers, fetch remote code or change the working tree. A scan must not repair or format files.

## 4. Content-addressed snapshots

A snapshot is an immutable manifest over normalized observations:

~~~text
SnapshotId = H(canonical_manifest)
~~~

The manifest includes schema version, scanner version, normalized root identity, observation time, source revision (when known), file records, skipped-input records and content digests. Canonical serialization defines key ordering, encoding, path normalization and newline handling.

A digest establishes content identity, not publisher identity. Optional signatures are a separate envelope that identifies the signing key and verification result. Never label a plain SHA-256 digest as a signature or trust decision.

Snapshot comparison reports added, removed, changed, unchanged and unobserved paths. An inaccessible or skipped path is not equivalent to a deleted file.

## 5. Hardware observations

Retain the current read-only discovery model. Separate raw processor-reported facts, OS-enabled state, derived usable features and benchmark observations. Keep bounded workloads with warm-up, repeat count, checksums, integrity checks and machine profile.

Do not write control registers, alter affinity/scheduling/frequency/voltage, access physical MMIO/DMA, flash firmware or install drivers. Simulation and fake backends remain visibly distinct from physical hardware.

## 6. Native architecture

Use small, typed native modules with explicit ownership and error results:

- observation source;
- path and input bounds validator;
- canonical manifest writer;
- digest provider;
- snapshot comparator;
- report renderer.

Do not add generic frameworks without a real boundary. Public record/ABI changes require versioning and fixtures. The user-facing CLI remains a thin entry point over the native core.

## 7. Acceptance criteria

The scanner is implemented only when read-only fixtures cover symlink escape, path traversal, duplicate paths, oversized files, inaccessible inputs and malformed metadata; canonical manifests produce stable digests; snapshots compare correctly; and tests prove that source files and repository state remain untouched. Hardware reporting preserves unknown values and repeatable measurement metadata.

## 8. Multi-level native workstation evolution

Pytyliki is improved as a native evidence and systems workstation. The C11 core and current interfaces remain the compatibility baseline until a Pytyliki-native replacement demonstrates parity; no third-language runtime is added.

| Level | Responsibility | Advancement gate |
|---|---|---|
| L0 — platform envelope | supported OS/CPU, privilege model, ABI and build profile | declared target matrix and reproducible build |
| L1 — native core | checked arithmetic, error model, allocation policy, buffers and common types | boundary, overflow, ownership and sanitizer tests |
| L2 — hardware observation | CPUID/XSTATE, topology, memory facts, clocks and platform probes | raw facts separated from OS-enabled and usable capabilities |
| L3 — bounded compute | CPU/memory/matrix workloads, warm-up, checksums and time budgets | repeatability, integrity and resource-limit tests |
| L4 — evidence model | observations, provenance, unknown/unsupported states and canonical snapshots | stable serialization, digest and snapshot-delta fixtures |
| L5 — public interoperability | versioned C ABI, caller-owned memory, layout and error semantics | ABI layout, size/version negotiation and ownership tests |
| L6 — CLI and automation | inspect, measure, report and compare workflows | deterministic machine-readable output and safe failure modes |
| L7 — Win32 workstation | navigation, visualization, settings, accessibility and diagnostics | UI-to-core separation, keyboard/scaling and responsiveness checks |
| L8 — packaging and federation | signed/reproducible builds and explicit Reaper/OPlague adapters | artifact provenance and contract compatibility tests |

The scanner and hardware observers remain read-only. A skipped, inaccessible or unknown input is never silently represented as an empty file, deleted path, zero measurement or supported capability.

### Implementation waves

1. Consolidate native core seams and checked boundary primitives.
2. Normalize hardware observations and preserve source/method provenance.
3. Establish canonical EvidenceFrame and immutable snapshot behavior.
4. Harden ABI and deterministic CLI workflows.
5. Separate Win32 presentation from core services and add accessibility/performance checks.
6. Complete parity-gated Pytyliki-native migration and versioned federation.

### Pytyliki pull-request taxonomy

Use focused families: core, platform, processor, memory, benchmark, evidence, snapshot, ABI, diagnostics, CLI, Win32, packaging or federation. Every PR declares read/write behavior, allocation and time bounds, ABI impact, test fixtures and the compatibility source it may retire. GUI changes cannot introduce hardware access.
