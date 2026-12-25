# Duck: three unified system programs (Reaper v1)

## Decision

Duck's canonical Pytyliki source catalogue contains 563 stable `duck.sys.*` records in 20 categories. The previous shape represented every utility as an independent disabled catalogue entry. This change keeps each source record and its permission/effect contract, but assigns the record to exactly one of three Reaper-owned system programs.

The 563 records are no longer treated as 563 separate executables. The three programs are the only top-level owners; the small operation handlers remain internal functions or native services.

## Three owners

| Program | Source records | Responsibility | Reaper module |
|---|---:|---|---|
| Duck Core | 361 | Boot/recovery policy, process and scheduler control, memory, devices, desktop/input, services/IPC, identity/session policy, diagnostics, power, virtualization and developer/system configuration | `kernel/duck_core.rpr` |
| Duck Storage | 132 | Filesystems/VFS, block-storage policy, packages, archives/compression, text/data, backup and integrity | `kernel/duck_storage.rpr` |
| Duck Net | 70 | Networking, socket/routing policy, security and identity-security checks, firewall admission and crypto operations | `kernel/duck_net.rpr` |

Totals: 361 + 132 + 70 = 563.

## Exact category mapping

| Owner | Categories | Count |
|---|---|---:|
| Duck Core | `boot-recovery`, `configuration-environment`, `desktop-input`, `developer-build`, `hardware-device`, `memory-management`, `process-job-control`, `resource-power`, `service-ipc`, `system-diagnostics`, `system-management`, `user-session`, `virtualization-isolation` | 361 |
| Duck Storage | `archive-compression`, `backup-integrity`, `package-management`, `storage-filesystem`, `text-data` | 132 |
| Duck Net | `networking`, `security-identity` | 70 |

The generated owner map is `catalogs/duck-three-system-programs.v1.json`. It includes all 563 IDs, all 20 source categories, source display names and purposes, required capabilities, requested effects, primitive requirements, and maturity/runtime/emission/execution fields. IDs and source records are not renumbered or deleted. Unknown categories fail closed.

## Reaper and native integration

- `kernel/duck_core.rpr`, `kernel/duck_storage.rpr` and `kernel/duck_net.rpr` are the three Reaper policy modules. They expose stable owner IDs, counts, category ownership, input validation, planning and capability admission, and explicit native-effect boundaries.
- `native/reaper/include/dak/reaper/system_programs.h` and `native/reaper/src/system_programs.c` provide the native three-owner registry and operation router.
- The router rejects unknown program IDs, unknown operations, cross-owner operations, absent adapters, missing capabilities and invalid host responses.
- The root install rules place the three Reaper modules under `share/duck/reaper/system` and the 563-record owner map under `share/duck/catalogs`. This packages them for Duck's Reaper loader; it does not create a missing loader or privileged provider.
- For operations already represented by ReaperSystem ABI v1, dispatch goes through `dak_system_invoke`, which rechecks ABI version, capabilities, bounded input/output sizes and host callback results.
- The current native operation ABI exposes process, thread, synchronization, filesystem, clock, network, crypto and desktop domains. `dak_system_program_for_category` nevertheless maps all 20 source categories to the correct top-level owner; it does not invent unimplemented low-level operations.
- CMake builds the router into `dak_reaper_system_abi` and registers `dak-system-programs-owner-routing` in CTest. `tests/test_system_programs.c` checks all 20 categories, all registered ABI operations, the 563-record count, capability denial, cross-owner denial, adapter absence and host-contract violations. The Reaper policy test is `tests/duck_three_system_programs.rpr`.

## Real implementation boundary

This is a unified and build-integrated three-program implementation layer, not a claim that every feature of all 563 source records is already backed by a hardware driver or live kernel service.

Facts about the existing platform which constrain what may be claimed:

1. The current kernel VFS is a small bounded in-memory filesystem. It is not yet a persistent block-device/filesystem stack. Duck Storage exposes path safety and volume accounting, but persistent writes require an attached block and filesystem adapter.
2. The kernel network tree contains IPv4 frame parsing/checksums, route structures, UDP socket machinery and capability-controlled firewall policy. That does not prove a live PCI/NIC driver or an active packet datapath; Duck Net requires those adapters before claiming physical network I/O.
3. Duck has a process manager, scheduler and physical frame allocator foundations, but some catalogue capabilities (for example, broad device control, power management, virtualization, package lifecycle and user-session services) still require their matching native service/driver backends.
4. The canonical source catalogue currently marks the 563 Pytyliki entries as `contract_only` / `not_connected` / `not_available` / `deny`. The three-program map preserves these facts rather than silently changing their maturity.

Consequently, policy checks and routing are implemented; a real privileged effect is available only where a trusted adapter is supplied and its capability is granted. Missing adapters return `adapter-unavailable`; they never return a fabricated success.

## Catalogue namespace note

`duck.sys.*` are the 563 stable identifiers in `Ivan-VHS/Pytyliki/integrations/duck/system-programs.v1.json`. DAK's existing `catalogs/duck-system-programs-3.v1.json` and `catalogs/duck-system-tools-native-evidence.v1.json` are a separate three-entry `DKSYS-*` native-evidence sample (initramfs, frame allocator accounting, firewall rule validation). They are retained unchanged and are not conflated with the 563 `duck.sys.*` source IDs.

## Build and verify

From the Duck repository root:

`sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_system_program_tests
ctest --test-dir build --output-on-failure -R dak-system-programs-owner-routing
cmake --install build --prefix /usr
`

The Python standard-library catalogue validator is registered as `dak-three-system-catalogue-contract` when Python 3 is available; it checks all 563 source IDs, all 20 categories, unique ownership and preserved source metadata. The Reaper source-policy test is evaluated with the repository's Reaper test runner; it is not proof of a privileged kernel effect. A release image must separately link the required native adapters and demonstrate their hardware/QEMU integration tests.
