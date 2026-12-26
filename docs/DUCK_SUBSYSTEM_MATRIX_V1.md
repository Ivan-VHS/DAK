# Duck subsystem matrix v1

## Purpose

This is the canonical language-ownership and dependency matrix for the two subsystem tables supplied for Duck. It contains 44 stable subsystem IDs. The JSON catalog is the source of truth; a build-time generator emits the C11 descriptor table consumed by the Duck subsystem registry.

The language columns are implementation guidance, not a requirement to write every subsystem in every listed language. The owning layer and versioned ABI determine which language may cross a boundary. Reaper remains the canonical system-language/compiler contract; native C11, Rust and C++ code must use explicit interfaces instead of duplicating runtime ownership.

## Maturity and evidence

Every broad subsystem in v1 starts as \`specified\` with \`none\` evidence. This is intentionally conservative. Existing source files, host tests, browser previews, a QEMU test, or an isolated library do not prove that the whole named subsystem is integrated.

Maturity levels are:

| Level | Meaning |
|---|---|
| \`specified\` | Ownership, dependencies and acceptance gates are declared. |
| \`implemented\` | The subsystem's required implementation scope exists. |
| \`tested\` | The declared subsystem tests pass at the stated evidence level. |
| \`integrated\` | It is wired into the canonical Duck boot/session and its end-to-end tests pass. |
| \`release_verified\` | A named release artifact passes its release and target qualification matrix. |

Evidence levels are \`none\`, \`source\`, \`host_tests\`, \`qemu\`, \`hardware\` and \`release\`. A component cannot advance to \`tested\` without host-test evidence, to \`integrated\` without QEMU evidence, or to \`release_verified\` without release evidence.

## Runtime advertisement gate

The C11 API in \`native/platform\` is a deny-by-default feature advertisement gate:

- General features require at least \`integrated + qemu\`.
- Privileged features require at least \`integrated + qemu\`, even if a caller asks for a lower bar.
- Hardware-bound features require at least \`integrated + hardware\`.
- Every transitive dependency must independently satisfy its required floor.
- Invalid IDs, duplicate IDs, unknown dependency bits, cycles, unknown flags and stale ABI versions fail closed.

Mora may use the registry to explain a component's state, but a row is not itself a capability grant. The Capability Ledger remains the authority source.

## Existing verified primitives

The catalog separately lists ten existing host-tested primitives with their exact source and test paths. These are narrow contracts, not completed product subsystems. In particular:

- the boot handoff validator does not prove BIOS/UEFI hardware coverage;
- the frame allocator does not equal a complete virtual-memory manager;
- the capability ledger does not mean syscall/IPC dispatch already enforces grants in the booted kernel;
- the device registry does not imply USB, PCIe, NVMe or GPU drivers;
- DABI64 host tests do not imply a complete ring-3 process runtime.

## Build and test

From the repository root:

\`\`\`sh
python tools/validate_duck_subsystem_matrix.py
python -m unittest discover -s tests -p "test_duck_subsystem_matrix.py" -v
cmake -S . -B build/subsystem-matrix -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build/subsystem-matrix --target dak_subsystem_registry_tests --parallel 2
ctest --test-dir build/subsystem-matrix --output-on-failure -R dak-subsystem-registry-contracts
\`\`\`

The generator is deterministic and produces a fixed-size, heap-free C catalog. The C registry supports up to 64 entries and validates dependencies without dynamic allocation or recursion.

## Explicit non-guarantees

This change does not implement every listed bootloader, CPU mode switch, scheduler, page-table manager, syscall handler, bus driver, GPU driver, filesystem, network protocol, compositor backend, desktop application, game compatibility layer or AI inference provider. Those require their own implementation slices, target-specific hardware, ABI contracts, security review and tests. No universal hardware compatibility claim is made.
