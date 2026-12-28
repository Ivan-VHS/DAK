# DAK OS — Sovereign System Layer 2027

**Contract:** `dak.sovereign-system-layer.v1`  
**Implementation:** Reaper IR policy + freestanding C11 catalogue/admission core  
**Scope:** one integrated system layer, 22 domain records, six architectural pillars

## What was unified

The 22 draft sections are now one dependency-ordered system graph rather than 22 independent pseudo-kernels. The graph is split into six coherent pillars:

| Pillar | Domains |
|---|---|
| Boot & Firmware | Firmware/GPT handoff, early bootstrap, Secure Boot |
| Kernel Execution | Scheduler/SMP, memory, capability security, DABI64/syscalls |
| Device Fabric | HAL/bus inventory, base driver contracts, hardware detection |
| Service & Storage | VFS, service supervisor, package management |
| Network & Experience | Network policy, display/compositor boundary |
| Recovery & Delivery | Live/rescue, safe partitioning, deployer, OOBE, QA, stress/recovery, build pipeline |

The single machine-readable registry is `catalogs/dak-sovereign-system-layer.v1.json`. The Reaper policy entry point is `kernel/sovereign_system_layer.rpr`; the allocation-free C11 contract is `include/dak/system_layer.h` + `foundation/system_layer.c`.

## Runtime ownership

- **Reaper IR** owns declarative policy, stable layer identities, dependency review and request admission planning.
- **C11 kernel contract** owns the fixed-capacity catalogue, dependency DAG validation, maturity gate, capability mask check and promotion evidence gate.
- **Existing DAK subsystems** remain the implementation owners: `duck_core.rpr`, `duck_storage.rpr`, `duck_net.rpr`, `system_manager.rpr`, existing boot contracts, device fabric, schedulers, allocators and DABI64 code.
- **Mora** presents live system capabilities; it must not display a subsystem as available merely because a catalogue entry exists.
- **VentuSample** remains the sole owner of audio/DSP. DAK's graphics layer covers display and composition only.

Reaper policy admission is not a privileged operation. The native kernel/service path must re-derive the caller identity, check the live capability ledger, validate pointers and resource limits, pin device generations and journal state changes immediately before doing work.

## Corrections applied to the source draft

The original illustrative code is not treated as a native kernel implementation. The integrated layer therefore corrects the architecture rather than copying unsafe fragments:

1. Firmware handoff is based on the repository's existing Limine boot contract. The sample `EFI_STUB_MAGIC` value is not a valid UEFI image signature, and the sample GPT routine is not used to silently create or rewrite a disk label.
2. Paging, GDT/IDT setup and context switching stay behind the existing x86_64 architecture code and bootloader contract. Reaper cannot replace assembly entry paths.
3. Scheduler/SMP policy does not send arbitrary startup IPIs. AP startup remains gated by architecture code, per-CPU stacks, interrupt setup and QEMU/hardware evidence.
4. Memory allocation uses the existing validated frame allocator/page-table contracts. The example `-1` pointer sentinel and unchecked `start * 4096` arithmetic are not carried forward.
5. PCI/ACPI discovery remains read-only until resource windows, MMIO mapping, DMA masks, interrupt routing and driver ownership are validated. Setting an MSI flag is not equivalent to configuring MSI-X.
6. Driver discovery is not driver readiness. The current layer does not claim NVMe queues, a complete NIC datapath or vendor GPU acceleration.
7. Syscall dispatch must validate the syscall number, caller, capability, pointer ranges, transfer lengths and return contract. It cannot directly index an unchecked handler table or trust caller-supplied registers.
8. Package installation is staged, signature-checked and rollback-capable. A manifest boolean alone is not a signature verification result.
9. Disk installation is add-only by default: use a reviewed free extent, separate backup medium, stable device identity and exact operation plan. Do not shrink, format or replace the whole disk implicitly.
10. Secure Boot is blocked until a signed loader chain, signing-key custody and firmware-specific validation exist. A SHA-256 checksum is not a code signature.
11. Audio initialization is intentionally absent from DAK's system layer; audio/DSP lives in VentuSample.

## Maturity is evidence, not marketing

The C registry uses this monotonic scale:

| Level | Meaning |
|---|---|
| `specified` | Contract and promotion gate exist |
| `policy-implemented` | Deterministic policy exists |
| `host-tested` | Host tests pass for the isolated contract |
| `build-integrated` | Source is in the documented native build graph |
| `boot-tested` | Exact target image passed its boot test |
| `hardware-qualified` | Exact physical device/firmware profile passed |
| `release-verified` | Reproducible build, recovery and signature evidence passed |

The initial status in the catalogue records the best supported source/build evidence in the repository; it does **not** assert that CI has just run, the current ISO boots on every machine, or that any driver is hardware-qualified. Promotion is stepwise. The C API rejects skipped levels and checks the evidence flags required for each next level.

## Safety and capability model

The C11 admission function takes a runtime maturity snapshot and a capability mask issued by the trusted kernel/service authority. It reports missing dependencies and missing rights without performing an effect. It fails closed for unknown IDs, invalid status values, insufficient maturity, missing dependencies and missing capabilities.

The installer policy is intentionally conservative:

- disk inventory and plans are read-only until explicitly approved;
- a new partition can only be added inside a reviewed free extent;
- backups must be on a separate device;
- whole-disk formatting and implicit filesystem shrinking are forbidden;
- simulated power loss is limited to disposable virtual/fault-injection fixtures.

## Build and verification

The C contract is part of the root CMake graph and of the freestanding Stage 1 kernel build.

```sh
cmake -S . -B build/monolithic-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/monolithic-native --parallel 2
ctest --test-dir build/monolithic-native -R dak-sovereign-system-layer --output-on-failure

make -C native/kernel clean
make -C native/kernel
```

When the Reaper runtime is available:

```sh
cd projects/reaper
python -m reaper ../../tests/reaper/sovereign_system_layer_tests.rpr
```

The boot-image CI is configured to run the CMake contract suite and the existing BIOS/UEFI QEMU Stage 1 build/boot checks when this layer changes.

**Release state:** integrated source/build contract. Not a claim of a complete production OS, native EFI stub, working PID 1, full driver set, Secure Boot release, or hardware-qualified ISO.

**SEAL THE BUILD. MANIFEST THE REALITY.**
