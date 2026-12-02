# DAK Language and Execution Architecture v1

**Contract:** `dak.language-architecture/v1`  
**Status:** specified architecture; implementation and kernel-enforcement evidence remain separate  
**Primary target:** x86-64 Intel/AMD  
**Compatibility track:** Elbrus, with an independent target profile and no inherited x86-64 ABI assumptions

## 1. Purpose

DAK uses three complementary language and execution domains. They are not interchangeable and must not converge into one oversized language.

- **Reaper** defines system semantics, contracts, policy, typed requests, service orchestration and user-space behavior.
- **Pytyliki / KREMNIY** owns native mechanisms, target-specific execution, privileged memory and device operations, and the system ABI implementation.
- **Ventu** defines bounded, reproducible audio/DSP computations in user space. It is a domain language, not a kernel language.

The shared boundary consists of versioned schemas, verified IR contracts, capabilities, native ABI records and conformance vectors. A component must not infer authority from another component's descriptive data.

## 2. Current repository facts

| Repository | Current implementation | Target of this profile |
|---|---|---|
| Reaper | Semantic Core v1, grammar profile, conformance corpus, bytecode VM, partial self-hosted compiler and experimental native subset | DAK system profile with explicit type/effect/ownership/budget semantics |
| Pytyliki | Native C11 workstation, measurements, memory/numerical primitives, C ABI and reference hardware contracts | KREMNIY native target profile and trusted DAK mechanisms |
| VentuSample | C++20 offline renderer with C11 DSP, bounded PCM16 WAV workflow and manifests | Ventu declarative audio graph language and eventual DAK user-space audio service |
| DAK | Reaper policy contracts, x86-64 Stage 1 evidence, native C11 bootstrap modules and host desktop | Actual native kernel mechanisms with verified Reaper/Pytyliki boundary and user-space services |

The profile does not reclassify current product code as a compiler, runtime or kernel service.

## 3. Authority and dependency direction

~~~text
              Reaper source / system contracts
                    |               |
             verified IR       service policy
                    |               |
                    v               v
            Pytyliki native    DAK service manager
            target adapter          |
                    |                |
                    +------ DAK kernel
                               ^
                               |
Ventu source -> typed audio graph -> Reaper admission
                               |
                               v
                        DAK audio service
                               |
                               v
                       Pytyliki backend
~~~

Dependency laws:

1. Reaper may depend on versioned native contracts, never native implementation internals.
2. Pytyliki consumes verified Reaper IR or normalized target requests; it does not parse .rpr or define Reaper semantics.
3. Ventu consumes its own graph contract and exposes typed audio jobs; it does not call kernel internals.
4. DAK owns the privileged validation boundary and rechecks every input before execution.
5. Native implementations may reject a request even after policy admission.
6. No user-space language can manufacture a kernel capability by writing a descriptor.
7. Host applications, workbenches and previews are not kernel executables.

## 4. Semantic separation

| Concern | Reaper | Pytyliki / KREMNIY | Ventu |
|---|---|---|---|
| Source grammar | Authoritative .rpr | No Reaper parser | Proposed .vnt |
| Types | System, process, capability, resource and policy types | Native address, frame, device and synchronization types | Audio, sample, graph and parameter types |
| Effects | Declares and checks requests | Implements native effect boundary | Pure/offline graph effects; no privileged effects |
| Memory | Declares bounds and ownership expectations | Allocates, maps, pins and validates memory | Declares buffer budgets and graph lifetimes |
| CPU | Schedules policy intent | Discovers and executes qualified native paths | Declares compute budget; no CPU control |
| Interrupts | Declares high-level admission policy only | Owns interrupt entry, ack and deferred work | No interrupt surface |
| Devices | Declares permitted service requests | Owns MMIO, ports, DMA and device drivers | Uses service-mediated audio endpoints only |
| Processes | Lifecycle and capability decisions | Process object, address space, syscall and context switch | Runs as a bounded user-space workload |
| Storage/network | Access policy and orchestration | Native VFS/network mechanisms | Local source/output through granted handles |
| Verification | Language conformance and policy fixtures | Native ABI, memory and hardware tests | Graph typing, determinism and signal evidence |

## 5. Canonical interfaces

The first integration increment must keep these contracts separate:

| Interface | Direction | Purpose | Status |
|---|---|---|---|
| reaper.semantic-core/v1 | Reaper internal | Current language meaning | Normative for existing slice |
| reaper.ir.v1 | Reaper → compiler/backend | Typed intermediate representation | Existing verifier; feature coverage bounded |
| reaper.dak-system-profile/v1 | Reaper → DAK policy/compiler | System type/effect/ownership profile | Proposed |
| pytyliki.c-abi.v1 | Host client ↔ Pytyliki | Existing metrics/native workstation operations | Existing; unchanged |
| pytyliki.dak-native.v1 | Reaper/DAK → Pytyliki native layer | Future fixed-width native execution requests | Proposed; not an ABI layout |
| ventu.audio-graph/v1 | Ventu → audio service | Typed audio computation graph | Proposed |
| dak.audio-service.v1 | Reaper/service → DAK audio service | Admission, resource and output contract | Proposed |
| reaper.dabi64.desktop.v1 | Desktop clients ↔ desktop host | Existing desktop message contract | Separate; not a kernel or compiler ABI |

No identifier in this table implies binary compatibility until a normative machine-readable schema and layout tests exist.

## 6. Privilege model

All source-language requests are untrusted at the native boundary, including requests produced by the compiler itself.

The DAK kernel validates:

- syscall number and ABI version;
- pointer range, size, alignment and address space;
- process identity and handle generation;
- capability kind, rights and revocation state;
- memory mapping ownership and permission transitions;
- resource budgets and per-process quotas;
- device identity and hotplug generation;
- DMA ownership and synchronization;
- message schema and maximum length.

A Reaper allow decision, a Ventu graph validation result or a Pytyliki descriptor is not a substitute for kernel validation. Every privileged action has a native owner and a negative test.

## 7. DAK subsystem allocation

| Subsystem | Policy/source owner | Native mechanism owner | First evidence gate |
|---|---|---|---|
| Loader and boot | Reaper boot contracts | Pytyliki boot and architecture code | BIOS/UEFI QEMU Stage 1 and malformed handoff tests |
| Physical memory | Reaper allocation/mapping policy | Pytyliki frame allocator | Exhaustion, overflow, double-free and map tests |
| Virtual memory | Reaper permission/admission rules | Pytyliki page tables and TLB | User/kernel isolation and permission-fault QEMU tests |
| Processes | Reaper lifecycle and capability policy | Pytyliki process/address-space/syscall code | Ring-3 entry, invalid syscall and teardown tests |
| Scheduler | Reaper task policy | Pytyliki timer/run queue/context switch | Preemption, starvation and deadline tests |
| IPC | Reaper message schemas and endpoint policy | Pytyliki queue storage and wakeup mechanism | malformed message, stale handle and backpressure tests |
| Security | Reaper MAC/capability policy | Pytyliki enforcement hooks and crypto primitives | deny-by-default and privilege escalation tests |
| Storage | Reaper mount/access/snapshot policy | Pytyliki VFS/block/driver mechanisms | crash consistency and untrusted media tests |
| Network | Reaper endpoints/firewall/service policy | Pytyliki NIC and protocol mechanisms | malformed packets, isolation and teardown tests |
| Graphics | Reaper window/frame/accessibility policy | Pytyliki input/framebuffer/GPU mechanisms | bounds, focus, presentation and device-loss tests |
| Audio | Reaper admission and session policy; Ventu graph | Pytyliki device/memory backend | offline graph proof first; realtime only after WCET and DMA gates |
| Services | Reaper lifecycle and dependency policy | Pytyliki process/IPC/timer mechanisms | restart bounds, cancellation and shutdown tests |

## 8. Staged implementation

### Stage A — language contracts

- Freeze Reaper's DAK type/effect/ownership profile without silently changing Semantic Core v1.
- Freeze KREMNIY address, frame, span, MMIO, DMA and interrupt-context contracts.
- Freeze Ventu graph types, frame-time semantics, deterministic seeds and resource budgets.
- Publish schemas and positive/negative vectors.

### Stage B — native primitives

- Complete bootstrap memory and frame allocator ownership transitions.
- Add page-table mapping and TLB invalidation.
- Add interrupt-safe deferred work and monotonic timer.
- Add syscall validation and process address-space isolation.
- Add bounded IPC, resource accounting and stale-handle rejection.

### Stage C — compiler and ABI

- Produce span-complete typed Reaper IR for the DAK-supported subset.
- Add verifier checks for address spaces, effects, capabilities and budgets.
- Implement a separate fixed-width Reaper/Pytyliki native bridge.
- Differentially test VM and native behavior against common conformance vectors.

### Stage D — service and user-space execution

- Start a minimal native service supervisor and capability broker.
- Integrate Ventu as a sandboxed offline audio job.
- Add local storage publication through validated handles.
- Add graphics/input/audio backends only when scheduler and process isolation are enforced.

### Stage E — release qualification

- Clean reproducible build;
- QEMU BIOS and UEFI boot;
- ring-3 process and syscall tests;
- page permission and IPC isolation tests;
- resource-exhaustion and denial tests;
- service teardown/restart and device-removal tests;
- provenance and ABI version verification;
- release artifact and rollback evidence.

## 9. Status vocabulary

- **specified** — a reviewed contract exists;
- **parsed** — source grammar accepts the construct and emits diagnostics;
- **typed** — type/effect/ownership checks are implemented;
- **lowered** — canonical IR is produced;
- **verified** — IR and required invariants are checked;
- **implemented-native** — a native mechanism exists;
- **conformant** — implementation passes the versioned cross-backend vectors;
- **target-verified** — actual QEMU or hardware evidence exists for the declared target.

Statuses are per feature, never inherited from a repository, language or parent subsystem.

## 10. Acceptance criteria

The architecture is complete only when:

1. every DAK executable source has exactly one semantic owner;
2. Reaper semantics are not duplicated in Pytyliki or Ventu;
3. all native interfaces are versioned, fixed-width and tested;
4. every privilege boundary validates inputs and capabilities again;
5. no interrupt path blocks or allocates from an unbounded heap;
6. memory, IPC, audio and scheduler work have explicit worst-case budgets;
7. positive and negative fixtures run in CI;
8. compiler/backend parity is demonstrated rather than inferred;
9. QEMU BIOS/UEFI and ring-3 tests prove actual execution;
10. README and release claims match the implementation ledger.

## 11. Explicit non-goals

This profile does not claim that DAK is a complete OS, that Pytyliki already has a general compiler, that Ventu already has a .vnt parser, that realtime audio is available, or that current Reaper policy contracts enforce privileged operations. It does not authorize third-language runtime dependencies in the shipped DAK product.


## 12. DAK build graph and bootstrap chain

Builds are part of the language architecture because target meaning, ABI identity, source ownership and generated artifacts must remain reproducible.

Reaper owns the declarative build graph: module identities, dependency versions, feature selection, policy checks, test obligations and artifact composition. Pytyliki owns native compilation/lowering, target-specific code generation, object validation, relocation handling, linker-layout checks and native ABI verification. The DAK image process assembles verified outputs with pinned external boot inputs. Ventu may produce user-space audio assets or a bounded service payload; it cannot contribute kernel entry code.

A release build records:

- source revision and content digest for every module;
- compiler, verifier and linker identities and versions;
- target profile, ABI, object format and relocation model;
- exact dependency digests and external input provenance;
- feature set, optimization profile and reproducibility settings;
- linker layout, entry symbol, stack and image-size ceilings;
- validation results, conformance vectors and QEMU boot evidence;
- final artifact digest and release manifest.

The build graph is acyclic. Release mode forbids ambient include/library discovery, unpinned network dependencies, arbitrary shell command execution and implicit host-architecture feature selection. Registered tools receive typed argument records, explicit input/output handles and bounded resource budgets.

The bootstrap chain is explicit:

1. pinned external boot input and verified stage-zero toolchain;
2. Pytyliki native bootstrap and target primitives;
3. Reaper frontend, semantic checker and IR verifier for the supported source subset;
4. verified IR and target-specific native lowering;
5. DAK kernel and service artifacts;
6. image assembly, provenance recording and QEMU BIOS/UEFI verification.

Self-hosting is not complete merely because a compiler is written in Reaper. It requires reproducible stage-0/stage-1 builds, matching semantic behavior, conformance parity, dependency closure and a documented recovery path if the bootstrap compiler fails.


## ASCII-first source input profile

All first-party language and DSL source intended for manual entry in DAK uses one keyboard-first ASCII surface. This applies to Reaper source, Pytyliki DSL/record syntax, proposed Ventu source and security policy fixtures.

- Keywords are lower-case English ASCII words.
- Identifiers match [A-Za-z_][A-Za-z0-9_]*.
- Use ordinary arithmetic characters `+`, `-`, `*`, `/` and `%`; use `==`, `!=`, `<=` and `>=` where common punctuation is clearer than a named predicate. Prefer the words `and`, `or`, `not`, `implies`, `maps_to` and named calls instead of `&&`, `||` or arrow operators.
- Prefer named operations such as `compose(a, b)`, `tensor_product(a, b)`, `direct_sum(a, b)` and `maps_to(source, target)` instead of requiring mathematical glyphs or hard-to-enter symbolic operators.
- Do not require Greek letters, Cyrillic identifiers, Unicode arrows, combining marks, emoji, decorative sigils, punctuation suffixes or case-only distinctions.
- UTF-8 remains allowed in strings, comments, documentation, localized UI text and rendered mathematical notation.

This input rule does not rewrite C11, C++20, Rust or other standard implementation languages. Their established grammars remain intact. It governs custom language surfaces, examples and DSL input. A syntax profile change must update its parser, schema, IDE highlighting, formatter, fixtures, bridges and downstream admission policy together.

The DAK Iron metadata admission policy accepts only `pytyliki.iron-syntax-ast.v2` version `2.0.0`. It remains metadata-only and never grants execution or hardware capabilities. The shared spelling policy is [Mobile-Keyboard Source Standard v1](https://github.com/Ivan-VHS/Reaper/blob/feat/mobile-first-source-syntax-2026-12-02/docs/MOBILE_KEYBOARD_SOURCE_STANDARD_V1.md).
