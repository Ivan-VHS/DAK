# OPlague — Modular Monolith Contract

**Status:** target architecture and migration gate; not a claim that every item is already implemented.

## Product boundary

OPlague is one device-inventory, driver-intelligence and controlled hardware-lifecycle product. The unprivileged inspection and planning core is authoritative. CLI and Workbench surfaces share that core. The privileged operation broker is the only intentional process boundary where the host security model requires elevation.

## Canonical modules

1. **Device Graph** — normalized device identity, topology and observed state.
2. **Package Lens** — bounded package parsing, hashes, metadata and signature evidence.
3. **Match Desk** — exact hardware-ID matching with explainable candidates.
4. **Driver Plan** — versioned, reviewable intended changes.
5. **Authorization Gate** — caller identity, operator approval, privilege and capability checks.
6. **Privilege Broker** — minimal allow-listed host operations; no arbitrary command execution.
7. **Recovery and Receipt** — pre-change evidence, ordered actions and post-change verification.
8. **Workbench Adapters** — CLI, desktop and report/export views.

These modules form one product domain. The broker remains a narrow trust boundary, not a reason to split the product into microservices.

## Monolith rules

- Default to read-only discovery, parsing, matching and planning.
- Keep privileged install/remove/enable/disable actions isolated behind the broker and gated by explicit approval.
- A valid package signature or compatibility match never grants execution authority.
- Keep one canonical device model, plan schema and evidence receipt.
- Do not duplicate device lifecycle logic in separate desktop, CLI or web implementations.
- Cross-repository contracts are versioned; no peer private source imports.
- Duck owns kernel/device ABI semantics; Pytyliki owns measurement evidence; Reaper owns language/compiler semantics.

## Build and verification gate

The default build must produce the inspection core and supported adapters from one source graph. Required checks: bounded parser tests, malformed-package fuzzing, identity/matching fixtures, authorization-negative tests, broker allow-list tests, recovery simulation, receipt integrity and host-independent tests. Real host mutation requires a separate qualified platform test and documented rollback evidence.

## Migration sequence

1. Inventory inspection, planning, UI, host adapter and privileged code separately.
2. Identify duplicated domain rules and consolidate them into the unprivileged core.
3. Route every mutation through the single typed broker interface.
4. Keep adapters thin and fail closed when capability or evidence is missing.
5. Retire duplicate paths only after privilege, recovery and compatibility tests pass.

## Acceptance invariants

- Read-only mode remains fully useful without elevation.
- Privileged operations are minimal, explicit, reviewable and auditable.
- No arbitrary package execution or unrestricted shell broker.
- Recovery limitations are stated honestly; rollback is never promised without evidence.
- A host preview is not proof of a qualified driver-management backend.
