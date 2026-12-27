# OPlague — Unified Modular Monolith Target

**Status:** architecture migration proposal, v1  
**Baseline:** current `ARCHITECTURE.md` and read-only inspection implementation  
**Product boundary:** device inventory, driver intelligence and explicitly authorized hardware lifecycle.

## Target shape

One Workbench and one application service graph over a shared domain core:

```text
CLI / Desktop Workbench
         |
     OPlague Facade
         |
Device Graph → Package Lens → Match Desk
         |                      |
         └──── Driver Plan ←────┘
                    |
              Policy Gate
                    |
         Privilege Broker (narrow)
                    |
              Host Adapter
                    |
       Change Receipt + Recovery View
```

Read-only inspection is the default path. Mutation remains a separately gated capability and is not implied by the existence of a module.

## Module ownership

- **Device Graph:** normalized devices, relations and observed state.
- **Package Lens:** bounded parsing, hashes, metadata and signature evidence.
- **Match Desk:** hardware-ID matching with explainable evidence.
- **Driver Plan:** versioned, reviewable proposed changes.
- **Policy Gate:** authorization and safety invariants.
- **Privilege Broker:** narrow allow-listed privileged operations only.
- **Recovery Point:** captured pre-change state and available restoration material.
- **Change Receipt:** ordered authorization/action/result/verification evidence.
- **Workbench:** CLI and desktop projections over the same application services.

## Monolithization rules

1. One canonical device graph and one package-inspection path.
2. Discovery, parsing, matching and planning run unprivileged.
3. Package parsing and signature validation never grant execution authority.
4. Privileged work is invoked only through the typed broker; arbitrary shell strings are forbidden.
5. Every mutation requires explicit user confirmation, policy approval, bounded scope, timeout and audit receipt.
6. If rollback cannot be guaranteed, disclose that before authorization.
7. Signature validity, publisher identity, package integrity and device compatibility remain distinct facts.
8. Unknown, stale, malformed or ambiguous evidence fails closed.

## Repository consolidation sequence

1. Inventory all inventory, package parsing, matching and report entry points.
2. Choose one Device Graph schema and one Package Lens implementation.
3. Route CLI and desktop operations through a shared application facade.
4. Define and validate versioned `driver-plan.v1`, `recovery-point.v1` and `change-receipt.v1` contracts.
5. Keep the broker disabled for unsupported operation classes; prove one supported operation end to end before expanding.
6. Remove duplicate paths only after side-effect-free parity tests and mutation safety review.

## Ownership boundaries

OPlague owns device/driver inventory and lifecycle plans. Duck OS owns its kernel and native driver ABI; Pytyliki owns benchmark evidence; Reaper owns general language semantics; VentuSample owns all audio/DSP. Exchange validated contracts, not internal implementations.

## Acceptance gates

- Inspection tests prove no host mutation.
- Malformed packages, traversal paths, invalid signatures and ambiguous IDs are rejected.
- Authorization, cancellation, partial failure and recovery are independently tested.
- Receipts make requested and observed host state distinguishable.
- Unsupported lifecycle operations remain visibly unavailable.

## Safety of migration

Do not turn this repository into an unrestricted driver installer or antivirus. Do not enable privileged execution merely to make the architecture appear complete.
