# DAK Capability Ledger v1

**Status:** native C11 kernel-core implementation with an independent contract-test workflow.  
**Scope:** bounded authority accounting and admission. It is not yet the process syscall path or a claim of a complete user-mode security boundary.

## Design

The ledger is a kernel-owned authority registry for typed resources. A capability binds one principal generation to one object generation, a rights set, a half-open address/range scope, a byte budget, an operation budget and an exclusive expiry deadline.

The native implementation uses fixed-capacity storage:

- 64 capability slots;
- 64 in-flight reservations;
- no heap allocation and no I/O in the ledger;
- C11 atomic serialization, with optional paired interrupt-save/restore callbacks for a privileged caller;
- slot generations plus a global epoch to invalidate stale references.

The defined resource classes cover memory, MMIO, port I/O, DMA, IRQs, CPU sets, processes, threads, IPC endpoints, storage, devices, graphics, audio, networking, power and event streams. A resource class is a type tag, not a driver implementation.

## Admission and delegation rules

Root issuance requires the exact kernel-authority principal supplied at ledger initialization. Each grant is bound to a nonzero object ID and object generation; no wildcard object handles are emitted.

Delegation is strict attenuation:

1. The child retains the exact resource type, object ID and object generation.
2. Child rights are a non-empty subset of parent rights.
3. The child's half-open range is contained by the parent's range.
4. The child's expiry cannot exceed the parent's expiry.
5. Child byte quota is escrowed from the parent's available quota.
6. Child operation quota is escrowed from the parent, and delegation itself consumes one parent operation.

A process generation is part of identity. Reusing a PID with a new generation cannot inherit the old principal's capabilities.

## Transactional use

Authorization is not an effect. A caller must successfully reserve before performing the resource operation.

A reservation checks the caller generation, capability epoch and slot generation, resource identity, rights, range, monotonic sequence, expiry and both quotas under one critical section. The accepted sequence advances exactly once.

- **Commit:** consumes the actual byte count; unused reserved bytes return to the capability. The operation quota remains consumed.
- **Abort:** restores the full byte reservation and the operation quota.
- **Replay:** a duplicate or skipped sequence is rejected. A rejected request does not advance the sequence.
- **Revocation:** outstanding tickets are cancelled, unused descendant escrow is returned only while the parent is still live, and the whole descendant subtree is invalidated.
- **Expiry:** prevents new admission. The reaper cancels outstanding work and reclaims an expired lineage.
- **Epoch advance:** kernel authority may move to a strictly greater epoch; every old capability and ticket becomes invalid.

The split between reserve and commit is intended to close the authorization/effect gap for operations whose resource drivers can obey the contract. The ledger cannot roll back an external device or storage effect that a driver performs before commit; drivers must reserve first and commit only after the operation's completion evidence is known.

## Concurrency and trust boundary

The lock is a short critical-section spin lock. Privileged integrations should provide both interrupt callbacks so a local interrupt cannot re-enter the ledger while it is held. Neither callback may call back into the ledger. NMI handlers and other non-maskable contexts must not call this API.

The ledger trusts the caller as a kernel-supplied principal identity. A future DABI64 syscall dispatcher must derive it from the current process object, not from a user-provided structure. Capability handles are slot/generation/epoch references, **not cryptographic bearer tokens**. User mode must receive opaque per-process handle-table indices and must never be allowed to submit raw kernel handles as authority. This version does not authenticate drivers or sign capability tokens.

The Reaper module at dak/kernel/capabilities.rpr is the executable reference-policy model. It does not replace the native C11 state machine or grant hardware access.

## Verification

~~~sh
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror \
  -I kernel/core kernel/core/capability_ledger.c \
  tests/test_capability_ledger.c -o capability-ledger-tests
./capability-ledger-tests
~~~

The root DAK CMake graph also builds the ledger as `dak_capability_ledger` and runs `dak-kernel-capability-ledger` through the ordinary repository CTest suite. This keeps the native capability core in the same baseline gate as the rest of DAK's C foundation; it does not add the ledger to the Stage 1 boot image.

The Reaper mirror at `policy/specs/security/capability_ledger.rpr` defines the same resource, rights, generation, range, expiry, delegation, sequence and quota admission rules. `policy/tests/capability_ledger_tests.rpr` runs on both Reaper's tree-walk and VM engines. The Reaper result is a policy parity check, not a privileged authorization decision.

The standalone kernel-core CMake project provides the same contract as a normal CMake/CTest target:

~~~sh
cmake -S kernel/core -B build/kernel-capability-ledger -DCMAKE_BUILD_TYPE=Release
cmake --build build/kernel-capability-ledger --parallel 2
ctest --test-dir build/kernel-capability-ledger --output-on-failure
~~~

The dedicated GitHub Actions workflow repeats the strict C11 build and an AddressSanitizer/UndefinedBehaviorSanitizer build.

Covered contracts include kernel-only root issuance, strict delegation attenuation, principal-generation binding, range checks, replay rejection, reserve/commit refunds, abort restoration, bounded reservation capacity, generation-safe slot reuse, parent-to-descendant revocation, expiry reaping and epoch invalidation.

## Integration boundary

The active x86-64 boot image remains Stage 1. This implementation adds and tests a reusable kernel-core authority subsystem; it does not claim that user processes, ring-3 syscalls, DMA, MMIO, IRQ routing, the scheduler, filesystems or device drivers already invoke it. Those callsites must be integrated behind verified DABI64 and driver contracts before this subsystem becomes an end-to-end system security boundary.
