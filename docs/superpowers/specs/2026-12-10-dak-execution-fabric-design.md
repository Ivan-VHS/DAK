# DAK Execution Fabric v1 — Design

**Status:** implementation slice proposed for host verification; not yet a kernel-wide production facility.  
**Repository:** `Ivan-VHS/DAK`  
**Date:** 2026-12-10

## Intent

Build DAK-owned, reusable native execution primitives for lifecycle state, bounded synchronization, work transport and deterministic numeric execution, together with an explicitly simulated quantum state engine. The result should be real C implementation with executable regression tests, not a catalogue of names or placeholders.

## Repository facts

DAK already has a freestanding C11 kernel foundation, a CPU/thread scheduler, kernel invariants, a capability ledger, DABI64 and DAK-specific code generation. It also has a host-side C17 `dak_system_runtime` library with system-operation authorization, bounded SPSC logging, dependency ordering, tensor shape validation, container/VM policy validation and target validation. Reaper owns the language frontend and general compiler semantics. DAK owns OS integration and DAK-specific native target backends.

These existing contracts are authoritative. The new work must not duplicate the compiler frontend, change public ABI layouts, route around capability policy, or link hosted C17 primitives into the freestanding kernel.

## Goals

- Add generation-tagged atomic state transitions with explicit stale-generation detection.
- Add bounded/non-blocking try-lock, semaphore and barrier primitives with documented memory ordering. Barrier participants are unique indices in a 32-bit arrival mask; contention returns immediately rather than spinning.
- Add a worker lifecycle state machine and a caller-storage SPSC work queue.
- Add checked row-major F32 matrix multiplication and vector dot product with fixed traversal order.
- Add a bounded state-vector quantum simulator with validated unitary single-qubit gates, CNOT, normalization checks and deterministic caller-supplied measurement samples.
- Add CTest coverage for success, invalid input, capacity, stale epoch, contention and malformed quantum states.
- Map every requested concept to an existing DAK subsystem, this implementation slice, Reaper ownership or a later explicit milestone.

## Non-goals

- No new general-purpose programming language frontend, lexer, parser, AST, bytecode VM, optimizer or JIT/AOT compiler. Those are owned by Reaper.
- No claim that the simulator uses physical qubits, quantum hardware, NPU or GPU acceleration.
- No claim of a complete process kernel, production SMP lock, hardware hypervisor, production sandbox or complete driver stack.
- No boot protocol, syscall number, DABI64 wire format, kernel scheduler or existing runtime ABI changes.
- No implicit worker thread creation: this slice defines safe state and queue primitives, while scheduling remains owned by the existing scheduler.

## Approaches considered

1. **Create a second general compiler/runtime in DAK.** Rejected: it duplicates Reaper and blurs language ownership.
2. **Extend the existing monolithic system-runtime source file.** Rejected: synchronization, queue and numeric ownership would become harder to isolate and test.
3. **Add small, separate C17 libraries beside the current runtime.** Chosen: `dak_execution_fabric` and `dak_quantum_simulator` expose narrow, host-testable APIs, keep existing ABI stable, and can later be connected to kernel/Pytyliki adapters behind explicit contracts.

## Architecture

### Execution Fabric

Public API: `native/reaper/include/dak/reaper/execution_fabric.h`  
Implementation: `native/reaper/src/execution_fabric.c`  
Tests: `native/reaper/tests/test_execution_fabric.c`

The API contains:
- a 64-bit packed generation/state word for compare-and-swap lifecycle transitions;
- a bounded try-lock with owner validation;
- a bounded counting semaphore;
- a generation-based non-blocking barrier with participant-index validation, duplicate-arrival rejection and at most 32 participants;
- a worker transition helper that rejects invalid transitions and stale generations;
- a bounded single-producer/single-consumer pointer queue using caller-owned storage;
- checked F32 row-major matrix multiplication and vector dot product.

### Quantum Simulator

Public API: `native/reaper/include/dak/reaper/quantum_simulator.h`  
Implementation: `native/reaper/src/quantum_simulator.c`  
Tests: `native/reaper/tests/test_quantum_simulator.c`

The simulator owns a caller-provided array of complex amplitudes. A fixed maximum qubit count bounds exponential memory. Every state is checked for shape and normalization. Single-qubit gates are accepted only when their 2×2 complex matrix is unitary within a documented tolerance. CNOT provides entanglement. Measurement accepts a caller-provided sample in [0,1), so tests are deterministic and no hidden RNG is required.

## Safety and compatibility

- All queues and simulators use caller-provided bounded storage.
- Validate pointers, dimensions, capacities, generation overflow and multiplication before writing outputs.
- No implicit allocation, I/O, thread creation, syscalls, device access or kernel privilege.
- Queue is explicitly SPSC; it is not safe for multiple producers or consumers.
- Lock is try-only; no unbounded spin loop.
- Barrier is non-blocking; it reports whether this arrival released the generation, rejects duplicate participant indices and returns BUSY on a competing CAS rather than retrying.
- F32 routines use a fixed scalar traversal order. Cross-target bitwise reproducibility is not claimed.
- Quantum simulator is classical state-vector simulation only.
- The first integration point is host-side CTest. Kernel adoption requires a separate freestanding API and IRQ/preemption/SMP review.

## Acceptance

- Both libraries compile with the repository's C17 warning profile.
- Every public operation has normal-path and relevant invalid/boundary tests.
- CTest includes the two new suites.
- Existing `dak-system-runtime-contracts` remains unchanged and passes.
- Documentation marks features as implemented, simulated, delegated to Reaper or planned; it does not mark the operating system/kernel as complete.
