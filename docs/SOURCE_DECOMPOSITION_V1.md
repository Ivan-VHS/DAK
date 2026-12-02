# DAK source decomposition v1

**Status:** first native source-boundary extraction implemented in CMake; OS policy/runtime migration remains staged.  
**Scope:** boot foundation, privileged native modules, Reaper policy sources, host applications and compatibility tooling.

## 1. Existing ownership boundaries

DAK must keep three implementation lifecycles distinct:

- Pytyliki owns native boot, memory, CPU, interrupt and hardware mechanisms.
- Reaper owns OS policy, services, orchestration, desktop/session behavior and application logic.
- Versioned schemas and ABI records own the shared boundary; neither side may infer authority from the other implementation.

The current tree deliberately keeps native foundation sources separate from the Reaper `.rpr` policy modules and the Python compatibility tools. Do not move the mixed `duckos/` tree wholesale: it contains both Reaper source and legacy host tooling, and a directory move would not establish executable-language parity.

## 2. Native CMake modules

The bootstrap build now exposes these independently buildable native libraries:

| Target | Source ownership | Direct dependency |
|---|---|---|
| `dak_boot_info` | `foundation/boot_info.c` | none |
| `dak_kernel_invariants` | `kernel/core/invariants.c` | none |
| `dak_frame_allocator` | `foundation/frame_allocator.c` | boot-info + invariant contracts |
| `dak_idt` | `foundation/idt.c` | none |
| `dak_gdt_descriptor` | `foundation/gdt_descriptor.c` | none |

`dak_interrupt_tables` remains an INTERFACE compatibility aggregate for IDT and GDT consumers. `duckos_boot_contract` remains the broader compatibility umbrella for existing bootstrap consumers. The IDT and GDT tests now link directly to their owning targets; the frame allocator test links to its own target and declared dependencies.

These are native C11 bootstrap modules. Their existence does not mean that every corresponding privileged kernel capability is active in the boot path.

## 3. Dependency direction

```text
dak_boot_info -----------+
                         +--> dak_frame_allocator
dak_kernel_invariants ---+

dak_idt                 independent leaf
dak_gdt_descriptor      independent leaf

compatibility aggregates --> leaf targets only
```

Forbidden dependencies include desktop/UI to kernel implementation, Reaper policy to privileged mechanisms, and host compatibility code to native device mutation.

## 4. Remaining source decomposition

### Reaper policy tree

The Reaper-authored `.rpr` modules under `duckos/kernel/`, `drivers/`, `security/`, `services/`, `storage/`, `network/`, `system/` and `ui/` must be migrated as domain-owned modules with explicit imports and versioned service contracts. Each extraction must preserve the public module path until all callers and conformance fixtures move.

### Compatibility and host tooling

Python sources under `duckos/` remain bootstrap/compatibility or host-inspection code. Keep them read-only where they inspect the host. Retire each module only after a Reaper/Pytyliki replacement reproduces its output, errors, limits and provenance. Do not create new Python product logic.

### Kernel and boot

`boot/`, `kernel/` and remaining native `foundation/` code require their own architecture/ABI dependency graph. Privileged sources, assembly entry points, linker layout and boot protocol must not be relocated until image construction, host tests and QEMU boot evidence consume the new paths.

## 5. Acceptance gates

Every source extraction must preserve boot protocol, ELF layout, memory-map interpretation, ABI versioning and on-disk formats; add malformed-input and overflow tests; link tests to the narrowest owner; pass a clean build and relevant boot smoke test; update all Reaper imports, CI path filters, docs and downstream references; and compare old/new behavior directly.

**This increment splits IDT and GDT descriptor compilation units. It does not claim a completed Pytyliki kernel, a migrated Reaper OS runtime, or retirement of Python compatibility sources.**
