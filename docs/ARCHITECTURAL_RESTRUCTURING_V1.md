# DAK architectural restructuring v1

**Status:** approved direction; staged migration, not a claim that every target component already exists.  
**Scope:** module decomposition, dependency inversion, contract isolation, native/policy separation and long-term retirement of compatibility code.

## 1. Architectural decision

DAK is the operating-system project. Reaper owns system policy and user-space behavior; Pytyliki owns native mechanisms. The repository must not let the current bootstrap implementation dictate the final ownership model.

The present tree contains three different kinds of implementation inside and around the legacy `duckos/` package:

- Reaper-authored `.rpr` policy and subsystem contracts;
- Python compatibility, inventory and host-tooling modules;
- native boot and kernel code under the separate `boot/`, `foundation/` and `kernel/` roots.

Those are different lifecycles and must become separately governed modules. This first increment records the boundary contract. It deliberately does **not** mass-move or rename source files before imports, build targets, test discovery, submodule pins and downstream references have been mapped.

## 2. Target ownership map

| Module boundary | Current locations | Canonical owner | Responsibility and rule |
|---|---|---|---|
| Firmware and image bootstrap | `boot/` | Pytyliki/native platform boundary | Firmware handoff, image construction and boot-stage transitions. Keep boot artifacts separate from OS policy. |
| Native kernel mechanisms | `kernel/`, hardware-facing parts of `foundation/` | Pytyliki | Privileged instructions, interrupt entry, memory mechanisms and hardware enforcement. Reaper must not bypass these mechanisms. |
| Stable boot/system contracts | `foundation/`, `schemas/`, selected `duckos/kernel/*.rpr` contracts | Versioned contracts; Reaper describes policy, Pytyliki validates native layouts | Keep wire layouts, ranges, ownership and ABI versions explicit. Never make policy descriptors masquerade as native enforcement. |
| OS policy and services | Reaper `.rpr` files currently under `duckos/kernel/`, `drivers/`, `security/`, `services/`, `storage/`, `network/`, `system/` | Reaper | Declarative service behavior, admission decisions, scheduling policy, recovery logic and user-space orchestration. No direct privileged mechanism. |
| Desktop and applications | `applications/`, `desktop/`, `mora/`, `portal/`, `duckos/ui/` | Reaper policy + separately owned host UI adapters | Keep native host-shell behavior separate from kernel/session enforcement. A browser preview is not a compositor. |
| Compatibility and host inspection | Python modules currently under `duckos/` and selected `tools/` | Temporary bootstrap/host tooling | Read-only or migration-only. Do not grow this into a second product runtime; retire each unit only after target-language parity. |
| External contracts and evidence | `catalogs/`, `manifests/`, `schemas/`, `tests/`, `evidence/`, `docs/` | DAK repository | One source of truth per contract; tests and evidence must state exactly which implementation and platform they cover. |

The machine-readable version is [`.architecture/module-boundaries.v1.json`](../.architecture/module-boundaries.v1.json).

## 2.1 Implemented native source decomposition

The initial CMake extraction now builds four independently owned libraries:

- `dak_boot_info` — boot handoff and memory-map validation.
- `dak_kernel_invariants` — bounded kernel invariant and accounting helpers.
- `dak_frame_allocator` — frame accounting/allocator contract; depends on boot information and kernel invariants.
- `dak_interrupt_tables` — x86_64 IDT and GDT/TSS descriptor construction.

The existing `duckos_boot_contract` name remains as an **INTERFACE compatibility umbrella**. Existing consumers can keep their target name while focused tests link directly to the owning library. This is a real build-boundary extraction, not a file move. The boot protocol and public structure layouts are unchanged.

## 3. Dependency direction

The allowed dependency direction is:

```text
versioned contracts and schemas
              |
              v
       Reaper OS policy
              |
              v
      narrow native request
              |
              v
   Pytyliki capability / ABI gate
              |
              v
     privileged mechanism
```

Host applications depend on user-space service contracts, not on kernel implementation files. Kernel mechanisms depend on stable low-level contracts, not on desktop, portal, application, browser-preview or Python compatibility modules.

The following edges are forbidden:

- Reaper policy directly performing MMIO, DMA, IRQ, port I/O, page-table or physical-memory operations;
- desktop/UI code importing kernel implementation details;
- kernel/native targets linking hosted Python, Qt, browser or portal dependencies;
- a compatibility module becoming the owner of a versioned contract;
- circular service dependencies or duplicated authority for the same ABI/schema.

## 4. Structural transformation sequence

### Stage A — inventory and ownership (this change)

Record each module's owner, current path, target owner, public contract, dependents and maturity. Preserve the existing paths and behavior. A file is not migrated merely because its extension or directory changed.

### Stage B — isolate boundaries without moving public contracts

Extract narrow interfaces around boot handoff, memory descriptors, driver admission, IPC, storage and service supervision. Keep versioned records in one canonical location. Add tests for malformed inputs, range overflow, unknown ABI versions, denied capabilities and failure recovery.

### Stage C — split mixed implementation roots

Move Reaper `.rpr` policy modules out of the mixed legacy package only in dependency-ordered slices. Move Python compatibility modules to a clearly labelled host/bootstrap area only after every import and test-discovery path is updated. Preserve compatibility entry points temporarily where downstream tooling still consumes them.

### Stage D — separate native mechanisms from policy

Transfer long-term native ownership to Pytyliki through explicit, versioned contracts. Keep the current C boot bridge and helper code only as bootstrap compatibility until Pytyliki replacements pass ABI, boot and regression parity. No stub, renamed file or unexecuted descriptor counts as a completed migration.

### Stage E — retire compatibility and normalize names

Remove old paths only after callers, submodules, CI filters, release packaging, docs, localized READMEs and downstream repositories have moved. Apply the DAK naming standard to new boundaries; do not rename stable public symbols for decoration.

## 5. Acceptance gates for every extraction

A refactor slice is complete only when all applicable gates pass:

1. The owner and dependency direction are explicit; no reverse or cyclic edge is introduced.
2. Public structures, boot protocol, ELF layout, driver ABI, package format, syscall contract and on-disk format are unchanged or explicitly versioned.
3. Valid, invalid, truncated, overflow and resource-limit cases have focused regression coverage.
4. The smallest affected test set, native CMake/CTest checks and relevant Reaper/Pytyliki contract checks pass.
5. A clean checkout reproduces the build inputs and records exact commands, revision and outcome.
6. The complete diff contains no accidental generated artifacts, path-only migrations or unverified capability claims.
7. Legacy and replacement behavior are compared directly; legacy-only tests do not establish parity.

## 6. Non-goals and safety constraints

This plan does not authorize a wholesale directory rename, a broad rewrite of the boot path, new privileged operations, driver installation, firmware modification or a second runtime. Host inventory remains read-only by default. CI may validate and build; it must not flash hardware, install drivers or execute untrusted payloads.

**First deliverable:** a stable module-boundary contract from which narrow, independently reviewable refactoring slices can be issued. The actual source migrations remain evidence-gated.
