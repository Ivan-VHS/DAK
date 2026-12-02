# Reaper / Pytyliki Spec v1 adoption in DAK

**Integration contract:** `dak.reaper-pytyliki-bridge/v1`  
**Status:** adoption boundary recorded; compiler/frontend integration is gated on upstream conformance evidence

## 1. Ownership

DAK consumes two separate contracts:

- Reaper `reaper.plan-ir/v1` for deterministic policy plans, dependency graphs, compatibility checks, lifecycle transition intent and admission decisions.
- Pytyliki `pytyliki.layout-contract/v1` and `pytyliki.kremniy/v1` for bounded native type-layout validation and the declared x86-64 hardware profile.

Reaper is the policy authority. Pytyliki is the hardware/layout validation authority. DAK remains the owner of kernel policy, driver lifecycle, physical mappings, interrupt dispatch, DMA setup and privilege boundaries.

A Plan IR `state_transition` describes a requested transition; it is not a DAK state mutation. A validated Pytyliki layout descriptor proves only the explicit descriptor's arithmetic and layout invariants; it does not map memory or authorize device access.

## 2. Target profile

The initial cross-project target identity is:

`x86_64-sysv64-lp64 / little-endian / freestanding / no_alloc`.

DAK must treat the target tuple as explicit metadata. A future Windows/LLP64, UEFI-specific, 32-bit, ARM64 or alternate object-format target requires its own versioned profile and conformance evidence. The current x86-64 probe does not qualify those targets.

## 3. Admission pipeline

The intended reviewable pipeline is:

```text
Reaper .rpr policy + compatibility contracts
    -> reaper.plan-ir/v1
    -> validate Plan IR and effect/budget closure
    -> Pytyliki layout/target descriptor validation
    -> DAK trusted adapter revalidates capabilities
    -> DAK lifecycle service performs an explicitly approved operation
    -> evidence/provenance record
```

The first four steps are validation-only. A successful result from either language is not a privileged capability. DAK must re-check authorization, resource ownership, device identity, address range, direction, alignment and lifecycle state immediately before an operation.

## 4. Fail-closed rules

- Unknown schema, ABI, target profile, effect, address domain or descriptor version is rejected.
- No implicit conversion exists between `phys`, `virt`, `mmio`, `port` and `dma`.
- Device writes, DMA submission, IRQ installation, firmware writes, driver loading and privilege transitions remain trusted DAK adapter operations.
- A deterministic plan cannot use clock, network, process or randomness effects.
- `no_alloc` and IRQ declarations require call-graph evidence from the implementation; a source annotation alone is not proof.
- Validation performs no execution, network access, filesystem mutation or hardware access.

## 5. Repository OS evidence model

The integration must be recorded as separate evidence for each artifact and implementation stage:

`specification_only -> contract_only -> source_generated -> compiled -> tested -> installable -> released`.

The current change supplies upstream specification/contract artifacts, a bounded .ptl layout/contracts frontend subset, a fixed-probe deterministic ELF64 ET_REL writer and native ABI/layout tests. It does not establish a complete .ptl frontend, automatic Reaper Plan IR producer, source-integrated ELF object backend, installed package or DAK release. Those remain distinct evidence transitions and must not be collapsed into a single "implemented" flag.

Repository OS should record at minimum: upstream repository and commit, contract schema/version, target profile, fixture manifest digest, CI run URL/status, toolchain identity, artifact digest (when an artifact exists), and the authority that approved any state transition.

## 6. Compatibility policy

The Reaper Plan IR, Pytyliki layout descriptor, existing Pytyliki C ABI and DAK kernel/driver ABI have independent version numbers. Compatibility is checked at each boundary; matching a language major version does not imply binary compatibility.

An incompatible field layout, calling convention, ownership rule, effect meaning or target profile requires a new major contract version and updated positive/negative conformance corpus. DAK must never guess a newer layout from a prefix or accept an unknown reserved field.

## 7. Pinned upstream evidence

The bridge CI checks immutable upstream snapshots rather than a moving default branch:

- Reaper: `be3b1189aeee3ad5aa5102afcc4988eea4b3564e`
- Pytyliki: `3f6f38c6dc5a28618d6053ffb0cd5a9db527cf5e`

Changing either pin is a reviewed compatibility update. The DAK workflow runs the Plan IR corpus from the pinned Reaper snapshot and the native layout, .ptl frontend, deterministic ELF64 probe-writer and ABI checks from the pinned Pytyliki snapshot.

## 8. Acceptance gates

DAK may label this bridge `contract-integrated` only after:

1. the Reaper Plan IR validator and full manifest pass on the selected upstream commit;
2. Pytyliki layout tests and x86-64 ELF64 ABI probe pass on the selected target toolchain;
3. DAK revalidates the bridge contract against its own kernel/driver adapter constraints;
4. evidence is attached to the Repository OS lifecycle record.

DAK may claim executable end-to-end integration only after a real Reaper Plan IR producer, a .ptl parser/layout evaluator, a real ELF64 object emitter and an end-to-end DAK adapter fixture are implemented and tested.
