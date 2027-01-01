# Duck Platform Layer Qualification v1

## Purpose

This change adds an auditable map for the 19 core/system rows and 25 graphics/desktop rows requested for Duck. The map preserves the requested primary/supporting language choices as a **target architecture**, while separately recording what source, contracts and tests are actually present in `Ivan-VHS/DAK`.

The map does not claim universal CPU, GPU, USB, NVMe, display or touchscreen compatibility. A language name, source file, UI surface, mock backend or catalogue record is not hardware support.

## Files and entry points

- `manifests/duck-platform-layer-map.v1.json` — the 44-layer implementation and gap inventory.
- `schemas/duck-platform-layer-map.v1.schema.json` — versioned JSON Schema.
- `tools/validate_duck_platform_layer_map.py` — checks IDs, dependency graph, ownership, maturity, safe repository-relative paths and source/test/contract file existence.
- `native/platform/include/dak/platform/layer_registry.h` and `native/platform/layer_registry.c` — fixed-capacity C11 evidence registry for runtime/build components that need to publish readiness metadata.
- `native/platform/tests/test_layer_registry.c` — negative and positive regression coverage for registry invariants.

The C registry is an evidence/maturity index only. It **does not grant capabilities**, load drivers, authorize a syscall, map memory or enable a device. Runtime authority remains with the kernel's capability ledger and the owning subsystem.

## Maturity and evidence rules

| State | Meaning |
|---|---|
| `planned` | No implementation of the requested capability was identified. A related mock, asset or UI prototype does not change this state. |
| `contract-only` | Policy, specification or UI contract exists, but not a complete native subsystem. |
| `partial` | Meaningful mechanisms exist, but the full subsystem contract is incomplete. |
| `source-present-unqualified` | Relevant code is present, but there is no complete target qualification evidence. |

The C registry additionally supports `specified`, `implemented`, `tested` and `qualified` evidence levels. The higher levels require monotonically stronger evidence: source revision + contract version; test-run ID + nonzero passed-test count; and qualification-run ID + target profile + target kind. Qualified dependencies must themselves be qualified for the same target profile and target kind.

`dak_layer_registry_supports()` returns true only for a fully qualified descriptor with a valid dependency graph and an exact target match. It does not infer support from an emulator run when the request is for physical hardware.

## Architecture and language ownership

The requested language matrix is retained verbatim as a design target. It is not an instruction to introduce every listed language or rewrite existing ownership. The checked-in `.vhs/language-profile.v1.json` remains authoritative:

- Reaper owns DAK-facing policy, service contracts and orchestration.
- Pytyliki owns bounded native mechanisms within its qualified boundary.
- DAK owns the operating system, hardware/driver integration, subsystem contracts and enforcement.
- C remains the required native implementation anchor for source-changing tasks.
- Assembly, C++, Rust, Python and other languages remain scoped to concrete targets and existing/approved adapters.

The requested “microkernel components” row is recorded as component-boundary work only. The existing product architecture is a monolithic kernel with user-space services; this inventory does not create a second microkernel architecture.

## Current observed gaps

The inventory records real existing boot, x86-64 context/interrupt, memory, syscall/DABI64, scheduler, PCI/device-fabric, network, VFS, GPU abstraction/recovery, framebuffer compositor, native Mora, input, settings and utility sources. Their individual state and source/test paths are listed in the JSON rather than being promoted to a blanket support claim.

Notable missing or unqualified areas include:

- USB host-controller/class drivers and NVMe device queues.
- Vendor GPU kernel drivers and real DX12/Vulkan/DRM backend qualification.
- A complete freestanding ring-3 process/service session connected end-to-end to Mora.
- A full production filesystem/block backend and crash-safe mount/write path.
- A complete display manager, renderer, 3D engine and native effects pipeline.
- Touchscreen controller support, native font shaping/rasterization, Lua GUI runtime and a full accessibility service.
- Named physical reference hardware profiles with repeatable boot, storage, network, display, input and power tests.

These are gaps, not features that can be made true by declaring them in a manifest.

## Target qualification

The manifest keeps QEMU BIOS, QEMU UEFI and physical x86-64 reference profiles separate. They currently remain `not_verified`. The pending Android/aarch64 reference profile remains blocked until an exact device model, boot chain, partition map, firmware/driver set, signing policy and tested recovery path exist.

A future qualification record must include the exact source revision, ABI/contract version, test run, qualification run, target profile and target kind. Physical support additionally requires physical-device evidence; a CI build or QEMU smoke test alone is not sufficient.

## Build and verification

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
  -DDAK_ENABLE_SANITIZERS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python tools/validate_duck_platform_layer_map.py --root .
python -m unittest discover -s tests -p 'test_duck_platform_layer_map.py' -v
```

A passing host test validates the C contract or inventory checker only. It does not qualify kernel boot, a physical driver, a monitor, a GPU, or the complete Mora session.

## Acceptance criteria

1. The JSON inventory contains exactly 44 unique, contiguous layer IDs.
2. The dependency graph is acyclic and every dependency refers to an existing layer.
3. Every cited source, test and contract path exists in the DAK repository.
4. The validator rejects repository path traversal and missing evidence paths.
5. No layer claims hardware qualification without target-specific evidence.
6. The C11 registry rejects malformed descriptors, missing evidence, dependency cycles, dependency maturity mismatches and cross-target qualification.
7. The registry remains separate from the capability/authorization ledger.
8. Existing boot, ABI, storage, driver and desktop contracts are not rewritten by this inventory task.
