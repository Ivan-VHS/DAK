# Duck Target Stack v1

**Contract:** `ivan-vhs.duck-target-stack.v1`  
**Status:** target architecture and evidence ledger  
**Primary target:** x86_64 (Intel/AMD)  
**Preserved target seams:** Elbrus (E2K) contract-only; AArch64 contract seam

## Purpose

This contract freezes the requested language ownership for 19 system layers and 25 GUI components. The canonical machine-readable map is `.architecture/duck-target-stack.v1.json`.

Language assignments describe target ownership, not the presence of a compiler backend, executable runtime, service, kernel integration, vendor driver or physical-device implementation.

## Ownership

- **Duck** owns the OS, boot path, kernel, DABI64 contracts, service boundaries, Mora integration and target evidence.
- **Reaper** owns language semantics, compiler and toolchain. Duck-owned `.rpr` files remain OS policy/integration source and do not acquire kernel privilege by their presence.
- **Pytyliki** owns bounded native mechanisms and qualified hardware evidence in its own repository. Duck owns OS-specific admission and integration.
- The remaining listed languages (C/C++, Rust, Assembly, Zig, Odin, Lua, QML, TypeScript, C#, Dart, Python and GLSL) are target assignments only for their corresponding components.
- VentuSample remains the sole audio/DSP implementation owner; this contract does not create a second audio engine.

## Maturity

| State | Meaning |
|---|---|
| `stage1_partial` | Native code is on active Limine Stage 1 and has focused tests; capability remains partial. |
| `native_host_partial` | Native/host-testable implementation exists; active kernel/session or physical device support is not implied. |
| `contract_only` | Policy, schema, ABI or host contract is tested; native privileged/runtime integration is not established. |
| `host_surface` | Browser or host-native UI exists and is tested; it is not a native Duck session. |
| `planned` | Target assignment only; no implementation/test evidence is claimed. |

## Current boundary

Duck's current architecture is a **modular monolith**, not a microkernel. Its active boot baseline is a Limine BIOS/UEFI x86_64 Stage 1. That path validates the handoff, initializes selected CPU/memory foundations, validates initramfs metadata and stops. It does not yet establish the complete DABI64 Ring 3 process path, persistent filesystem, PID 1/service supervisor or native Mora session.

Hardware claims must remain narrow: PCI interfaces do not prove USB/NVMe, GPU abstractions do not prove vendor acceleration, host Wayland does not prove a Duck-native compositor, input contracts do not prove touchscreen support, and font catalogues do not provide shaping/rasterization engines.

## Validation

From the repository root:

```sh
python tools/validate_duck_stack.py
python tools/validate_duck_stack.py --self-test
```

The validator checks exactly 19 + 25 components, unique IDs, language fields, dependency references and cycles, repository-local evidence paths, maturity/evidence consistency and negative cases. It does not compile or execute referenced modules and does not certify hardware.

## Promotion rule

Promote a component only when the same named target profile has an owned implementation/build target, versioned ABI/IPC/resource contracts, positive/negative/boundary tests, integration tests in Duck's actual execution path, exact-commit build/boot/device evidence and documented limits/recovery. No universal “supports everything” claim is valid before each applicable component passes its own target-specific gate.
