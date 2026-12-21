# DAK Execution Fabric v1 — Capability Map

**Scope:** native, host-testable first slice. A capability is marked implemented only where this revision contains executable code and tests. A catalogue entry or ABI declaration alone is not proof of an operational kernel service.

## Added in this branch

| Capability group | DAK implementation | Contract / boundary |
|---|---|---|
| Atomic state / atom | `DakFabricAtomicState`, packed generation+state word, one-shot CAS transition | Detects stale epochs and generation exhaustion; host C17 only |
| Synchronization | owner-checked try-lock, bounded semaphore, 32-participant generation barrier | No unbounded wait; caller supplies stable unique owner IDs and participant indices |
| Worker / pool coordination | worker lifecycle state machine and caller-storage SPSC work queue | Queue has one producer and one consumer; it transports work but does not create OS threads |
| Numeric execution | fixed-order F32 vector dot product and row-major matrix multiply | Checked shape, capacity and output/input aliasing; not an NPU/GPU kernel |
| Qubit / quantum state | state-vector simulator, up to 10 qubits, complex amplitudes | Classical simulation with bounded caller storage; not physical qubits |
| Superposition / unitarity | Hadamard and validated 2×2 unitary single-qubit gates | Unitarity and state normalization checked within `1e-9` tolerance |
| Entanglement / measurement | CNOT and measurement collapse with caller-supplied sample | Deterministic tests; caller provides sample in `[0,1)`, no hidden RNG |
| Build / verification | two C17 static libraries and two CTest suites | Host build proof only; no claim of boot/SMP/physical accelerator qualification |

Public interfaces:
- `native/reaper/include/dak/reaper/execution_fabric.h`
- `native/reaper/include/dak/reaper/quantum_simulator.h`

Implementations and tests:
- `native/reaper/src/execution_fabric.c`
- `native/reaper/src/quantum_simulator.c`
- `native/reaper/tests/test_execution_fabric.c`
- `native/reaper/tests/test_quantum_simulator.c`

## Already present in DAK

| Requested concepts | Existing source of truth | Maturity note |
|---|---|---|
| Kernel, monolithic/hybrid architecture, boot path, kernel invariants | `docs/DAK_KERNEL_ARCHITECTURE_V2.md`, `docs/DAK_NATIVE_KERNEL_CORE_V1.md`, `kernel/core/` | Native bring-up path exists; not a claim that every kernel subsystem is production-complete |
| CPU scheduling, thread state, per-CPU state | `kernel/processor/scheduler.h`, `kernel/processor/scheduler.c` | Existing scheduler remains the thread owner; this branch does not replace it |
| DABI64, native backend/code generation | `native/reaper/src/dabi64.c`, `native/reaper/src/codegen_dak_dabi64.c`, `native/reaper/src/codegen_dak_lir.c` | DAK-specific target backend; not a second language frontend |
| Runtime service-operation registry and authorization | `native/reaper/include/dak/reaper/system_runtime.h`, `native/reaper/src/system_runtime.c` | Registry/policy contracts do not imply every operation has a kernel implementation |
| Dependency graph and topological ordering | `dak_system_runtime` dependency APIs | Graph ordering is present; this branch adds work transport, not a new general graph language |
| Bounded log/telemetry ring | `DakSystemLogRing` in `system_runtime.h/.c` | Existing SPSC logging ring remains separate from the new generic work queue |
| ACPI checksum, firmware/package validation, target validation | `system_runtime.c` | Validation adapters/contracts; no universal firmware or hardware support claim |
| Tensor shape validation | `dak_system_tensor_matmul_validate` | Shape validation existed; this branch adds F32 dot/matrix arithmetic, not all tensor datatypes |
| Container and VM profile validation | `system_runtime.c` | Policy/profile validation is not the same as an enforced container or hypervisor |
| Atomic update/recovery and consistency rules | `aur/`, `kernel/core/invariants.c` | Existing transaction/recovery and invariant facilities remain authoritative |
| Release/build/CI progression | `CMakeLists.txt`, `.github/workflows/` | Build and tests are automation; production deployment still needs a target-specific release gate |

## Owned by Reaper, integrated by DAK

These are language/compiler concepts, not separate DAK kernel implementations. Reaper remains the owner of the general-purpose language pipeline; DAK owns its system ABI and target-specific backend integration.

| Requested concepts | Ownership / DAK integration |
|---|---|
| Lexer, token, parser, AST, frontend, semantics, pragmatics | Reaper frontend and language model |
| Preprocessor, macro system, metaprogramming, metacompiler | Reaper language/compiler ownership |
| IR, lowering, optimizer, transpiler, bytecode and generic translator | Reaper compiler pipeline |
| JIT, AOT, cross-compiler and generic assembler | Reaper compiler/toolchain; DAK supplies/qualifies DABI64 and platform-specific backend contracts |
| Code generation and native binary/object/image output | Reaper compiler plus DAK-owned DABI64/LIR backends and OS loader contracts |
| Standard, ABI, calling convention, FFI and module contracts | Versioned Reaper↔DAK interfaces; preserve boot, syscall, binary and driver ABIs |

This division intentionally avoids a duplicate lexer/parser/AST/compiler in the operating-system repository.

## Existing contracts versus complete hardware mechanisms

| Requested concepts | Current DAK treatment |
|---|---|
| Bootloader, kernel, syscall, interrupt, driver, registers, bus, cache, stack, heap, allocator | Implemented in selected bring-up/ABI layers and architecture contracts; target and device coverage remains staged |
| Socket, pipe, mutex, semaphore, polling, event loop, daemon, service, stream, worker, thread, pool | Runtime operation contracts and/or scheduler primitives exist; new branch adds bounded coordination primitives, not all service adapters or thread-pool policies |
| Container, sandbox, hypervisor, virtual machine | Profiles and policy validation exist; full enforced isolation and hardware hypervisor qualification remain separate work |
| Cache coherence / hardware coherence | Not claimed by this branch; software state coherence and consistency contracts must not be confused with CPU cache-coherence protocols |
| GPU/NPU/tensor core, DMA and hardware quantum processor | Not implemented by this host-only slice; require device-specific code, firmware/driver ABI and target tests |
| Production, uptime, deployment, release | Repository CI/build support exists; production status requires the complete kernel, target hardware and release gates to pass |

## Vocabulary and architecture qualities

The user's terms “integral”, “consistent”, “coherent”, “homogeneous”, “autonomous”, “hermetic”, “unified” and “standard” are treated as architecture properties rather than invented standalone subsystems:
- **Integral / unified:** versioned module boundaries and DAK-owned integration points; no duplicate general compiler.
- **Consistent / invariant:** checked state transitions, generation counters, range checks and existing kernel invariant ledger.
- **Coherent:** shared ownership and lifecycle contracts. This is not a claim of cache-coherence hardware.
- **Homogeneous / standard:** C17 build profile, versioned public API and common CTest verification.
- **Autonomous:** caller-owned bounded storage and no hidden allocation, RNG, I/O or worker creation in the new libraries.
- **Hermetic:** explicit storage and host-only scope; the new code does not cross kernel privilege boundaries.
- **Atomic:** single-CAS lifecycle transitions and atomic queue/synchronization state.
- **Unifix:** treated as the requirement for one stable DAK integration/ABI contract; no undefined proprietary instruction set or compiler is invented.

## Explicitly not complete

The following remain future work rather than implied by the new API:
- actual OS worker creation, worker pools, daemon/service lifecycle binding and multi-producer queues;
- per-CPU/IRQ-safe freestanding locks, scheduler integration and SMP verification;
- complete bytecode VM/JIT/AOT execution, compiler frontend and general cross-compilation (owned by Reaper/toolchain);
- fully enforced sandbox/container/hypervisor paths;
- tensor kernels beyond F32 dot/matmul and device acceleration;
- physical quantum hardware adapters, fault-tolerant qubit control and hardware calibration.

## Verification record

Focused native checks:
- C17 compile with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`: both test binaries passed.
- Isolated CMake Release build with AddressSanitizer/UBSan enabled: both registered CTest tests passed; test files explicitly undefine `NDEBUG` to keep assertions active.
- The complete root DAK configure/build/CTest was not run in the local environment because a repository clone failed at DNS resolution. The GitHub branch checks are the required next verification gate.
