# Kaskad-derived mathematical capabilities for DAK

**Status:** implementation roadmap; all capabilities below are proposed until backed by code, tests and a reviewed contract.

## Product goal

Apply Kaskad's typed-object, invariant, dependency and evidence discipline to DAK's system layers. DAK consumes selected mathematical methods; it does not import K3 as a kernel axiom or turn research notation into privileged behavior.

## Proposed capabilities

### 1. Subsystem invariant registry

Represent each subsystem contract with a stable ID, typed inputs/outputs, preconditions, postconditions, resource limits, failure modes and evidence references. Link boot handoff, frame allocation, memory maps and future scheduler/filesystem boundaries to the exact contract revision.

### 2. Resource-bound calculus

Provide checked calculations for page counts, address ranges, alignment, allocation sizes and bounded capacities. Use overflow-safe arithmetic and explicit units. Reject ambiguous units, wraparound and unproven assumptions before a value reaches a low-level boundary.

### 3. Dependency and impact graph

Build a typed DAG across contracts, implementation files, tests, boot stages and policy definitions. Detect missing dependencies, cycles, stale evidence and changes whose dependent tests/contracts were not updated.

### 4. Proof-obligation reports

For each critical invariant, distinguish: formally proved, statically checked, runtime asserted, QEMU-tested, manually reviewed and not yet verified. A boot test is evidence for the tested path, not proof of all kernel states.

### 5. Counterexample fixtures

Add negative fixtures for invalid boot information, misaligned ranges, arithmetic overflow, exhausted allocators, inconsistent descriptors and unsupported state transitions. Keep each fixture tied to the invariant it challenges.

## Architecture constraints

- Reaper remains the policy/reference language; native enforcement must be implemented and verified separately.
- Do not imply process isolation, scheduler, syscall ABI, filesystem or driver loading before those subsystems exist.
- No Kaskad runtime dependency in the boot path.
- No floating-point or arbitrary-precision dependency in early boot; use bounded integer routines suitable for the target layer.
- Preserve existing boot, memory and host-desktop boundaries.
- Any hardware-facing behavior remains behind explicit contracts and test backends until implemented.

## Suggested contract shape

Each invariant record should carry `id`, `subsystem`, `statement`, `types`, `preconditions`, `postconditions`, `bounds`, `evidence[]`, `source_revision` and `status`. Version the schema before adding producers.

## Delivery slices

1. Inventory current subsystem contracts and their tests.
2. Add the invariant registry and validator as documentation/data-only change.
3. Add overflow/alignment reference routines with boundary tests.
4. Connect boot-stage evidence and QEMU artifacts to invariant IDs.
5. Add dependency-impact checks to CI.

## Acceptance

Every claimed invariant resolves to an implementation or is marked planned; numeric bounds are explicit; negative cases are tested; stale evidence is detectable; no test result is labelled a mathematical proof.
