# DAK Execution Fabric v1 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add testable DAK-owned native execution and quantum-simulation primitives without duplicating Reaper or changing existing kernel/runtime ABIs.

**Architecture:** Two additive C17 libraries: `dak_execution_fabric` for atomics, bounded synchronization, worker state, SPSC transport and F32 operations; `dak_quantum_simulator` for bounded complex state-vector simulation. Both remain host libraries until separately qualified kernel/Pytyliki adapters exist.

**Tech Stack:** C17, CMake, CTest, C11/C17 atomics, standard C math library.

**Spec:** `docs/superpowers/specs/2026-12-10-dak-execution-fabric-design.md`

## Global Constraints

- Preserve C17 and the existing `dak_system_runtime` ABI.
- DAK owns OS integration; Reaper owns the language frontend and general compiler; Pytyliki owns qualified bounded native mechanisms.
- Keep freestanding kernel code separate from hosted C17 libraries.
- Bound storage and validate every pointer, capacity, dimension and integer operation.
- SPSC means exactly one producer and one consumer.
- No physical quantum-hardware, complete-kernel, production-SMP or complete-hypervisor claims.
- Every executable change has C implementation and C regression tests.
- Do not merge to `main` or publish a release as part of this implementation.

## Review Focus

1. State generation reaches `UINT32_MAX`; transition must fail without changing the packed word.
2. A non-owner attempts to unlock; the lock must remain held.
3. SPSC producer wraps at the end of caller storage; ordering and full/empty behavior must remain correct.
4. Matrix output overlaps an input or size arithmetic overflows; reject before modifying output.
5. Quantum input is unnormalized, a gate is non-unitary, or measurement chooses an impossible branch; reject safely.

---

### Task 1: Execution Fabric synchronization and transport

**Files:**
- Create: `native/reaper/include/dak/reaper/execution_fabric.h`
- Create: `native/reaper/src/execution_fabric.c`
- Create: `native/reaper/tests/test_execution_fabric.c`
- Modify: `CMakeLists.txt`

**Interfaces:**
- `DakFabricAtomicState`: packed generation and state.
- `dak_fabric_state_init`, `dak_fabric_state_load`, `dak_fabric_state_transition`.
- `DakFabricLock`: owner-checked try-lock/unlock.
- `DakFabricSemaphore`: bounded try-wait/post.
- `DakFabricBarrier`: generation-based non-blocking arrival with unique `participant_index`, 32 participants maximum, duplicate-arrival rejection and a single CAS attempt.
- `dak_fabric_worker_transition`: validates worker state transitions and generation.
- `DakFabricQueue`: caller-storage SPSC pointer queue.

- [x] Write tests for generation transition, stale generation, generation exhaustion, lock contention/owner checks, semaphore empty/full, barrier generations/duplicate arrivals, worker lifecycle and SPSC wrap/full/empty.
- [x] Build and run the focused test before implementation; the missing symbols produced the expected link failure.
- [x] Implement the tested APIs in C17 with bounded one-shot atomic attempts.
- [x] Build and run the focused test; both libraries passed strict C17 compile and focused test execution.
- [ ] Run existing `dak-system-runtime-contracts` and the complete CTest suite.
- [ ] Commit the task on `feat/dak-execution-fabric-v1`.

### Task 2: Deterministic numeric execution

**Files:**
- Modify: `native/reaper/include/dak/reaper/execution_fabric.h`
- Modify: `native/reaper/src/execution_fabric.c`
- Modify: `native/reaper/tests/test_execution_fabric.c`

**Interfaces:**
- `dak_fabric_vector_dot_f32`: fixed-order vector dot product.
- `dak_fabric_matmul_f32`: checked row-major F32 matrix multiplication.

- [ ] Add tests for normal products, zero dimensions, incompatible shapes, insufficient capacity, pointer/size overflow and output/input overlap.
- [ ] Run the focused test and confirm failure because the new APIs are absent.
- [ ] Implement checked size/range validation before writes and fixed-order scalar loops.
- [x] Run focused tests and the isolated two-target Release+ASan/UBSan CTest suite (2/2 passed). The full DAK root suite remains pending GitHub CI.
- [ ] Commit the task.

### Task 3: Bounded quantum state-vector simulator

**Files:**
- Create: `native/reaper/include/dak/reaper/quantum_simulator.h`
- Create: `native/reaper/src/quantum_simulator.c`
- Create: `native/reaper/tests/test_quantum_simulator.c`
- Modify: `CMakeLists.txt`

**Interfaces:**
- `dak_quantum_state_init`: caller-owned amplitudes, bounded qubit count and basis state.
- `dak_quantum_state_validate`: shape, finite amplitudes and normalization.
- `dak_quantum_apply_single_qubit`: validated 2×2 unitary transform.
- `dak_quantum_hadamard`: Hadamard on a selected qubit.
- `dak_quantum_cnot`: controlled-not entangling gate.
- `dak_quantum_measure`: deterministic measurement using caller-provided sample in [0,1).

- [ ] Add tests for basis state, Hadamard superposition, Bell-state entanglement, unitary rejection, normalization drift, invalid qubit indices, capacity and deterministic collapse.
- [ ] Run focused test before implementation and verify it fails due to missing API.
- [ ] Implement bounded state-vector operations without hidden allocation or RNG.
- [x] Run focused tests and the isolated Release+ASan/UBSan suite (2/2 passed); full DAK root CTest remains pending GitHub CI.
- [ ] Commit the task.

### Task 4: Coverage map and verification record

**Files:**
- Create: `docs/DAK_EXECUTION_FABRIC_V1.md`
- Create: `.vhs/tasks/dak-execution-fabric-v1.json`
- Create: `docs/engineering/next10/dak-execution-fabric.md`
- Modify: no other source unless tests expose a defect.

- [ ] Map requested concepts to existing DAK components, new implementation, Reaper-owned toolchain, simulated capabilities and future hardware work.
- [ ] Record exact CMake/CTest commands and observed output.
- [ ] Re-read the spec, plan, diff and repository AGENTS.md.
- [ ] Perform an independent self-review because no subagent reviewer is available in this session; record limitations and any deferred findings.
- [ ] Commit documentation and verification evidence.

## Verification commands

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_ENABLE_SANITIZERS=ON -DDAK_BUILD_NATIVE_DESKTOP=OFF
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

The host CTest results prove only the host targets exercised. They do not prove a kernel boot, SMP safety, real device support, production sandbox isolation, JIT execution or quantum hardware.
