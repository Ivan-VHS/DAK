# Duck Polyglot Support Contract v1

**Product:** Duck OS  
**Contract:** `duck.language-matrix.v1`  
**Native ABI:** `dak_language_module_v1`  
**Status:** initial integration contract; not a universal toolchain or hardware-support guarantee

## Purpose

This change makes the requested 19-layer language plan machine-readable and checks it against the real repository. It adds a small C11 contract library for checking a module's declared language/layer pair, ABI version, target architecture, maturity, capability requirements and dynamic-load policy.

The matrix is stored in `native/language_contract/duck-language-matrix.v1.json`. The accepted primary/additional language pairings match the Duck layer plan. `tools/validate_duck_language_matrix.py` rejects missing layers, role drift, unknown languages, missing evidence, path traversal and unqualified claims.

## Integration boundaries

- **Reaper** owns Duck policy, system contracts and orchestration.
- **Pytyliki** owns bounded, qualified native mechanisms and target-specific operations.
- **C11 and Assembly** implement native/freestanding mechanisms and explicit ABI glue.
- **C++20** belongs at desktop, windowing and user-space/game runtimes; it is not assumed in freestanding kernel targets.
- **Rust** is an opt-in adapter/component language. A role in the matrix is not proof of a Rust compiler backend, no_std integration, driver safety or kernel execution.
- **Python** is for build/test tooling and supervised host/user-space workloads; it is not a boot, kernel, interrupt or native-driver language.

A language pairing describes an allowed engineering role, not proof that its compiler is installed or that a layer is complete. Maturity is tracked as `specified`, `source-present`, `host-tested`, `target-tested` or `hardware-qualified`. Only evidence-backed transitions may raise the state.

## C contract behavior

`dak_language_contract_role()` reports the declared primary/additional role. `dak_language_contract_validate()` checks a module descriptor and the matrix pairing. `dak_language_contract_preflight()` additionally checks target, minimum maturity and capabilities.

Dynamic loading is deliberately constrained:

1. Boot, kernel and driver layers reject dynamic loading in v1.
2. User-space dynamic loading must be explicitly enabled by policy and requires operator approval, a verified signature and a sandbox flag.
3. A descriptor does not itself execute code, load a driver, change kernel state or grant capabilities.
4. The C11 library is a preflight contract. It is not yet wired into the ELF loader, service module registry or a live RCC activation path.

## Build and verify

The root CMake project includes `native/language_contract`. From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The C tests cover valid roles, invalid descriptors, unsupported language/layer combinations, ABI mismatch, target mismatch, maturity/capability gates, forbidden kernel dynamic loading and the required user-space dynamic-load guards. When Python 3 is available, CTest also runs the manifest audit and its path-confinement self-test.

## Current support gaps

The current repository contains source evidence for boot and x86_64 entry, DABI64 syscall glue, C11 memory/driver mechanisms, Reaper kernel and service contracts, PCI/PCIe discovery, a GPU runtime/fault guard, VFS/network policy, a native desktop shell, Python tooling and C++ game hosts.

The following remain incomplete or unqualified: a fully boot-qualified multi-architecture bootloader; full CPU privilege/context switching and SMP; production USB host-controller and NVMe drivers; vendor GPU drivers and broad acceleration; complete network device/data plane; all filesystem formats and crash-recovery paths; a C++/Rust compositor implementation matching the proposed split; Rust native kernel/driver execution; AI accelerator/runtime qualification; and physical-hardware coverage beyond the exact recorded test targets.

A source file, manifest entry, parser, build target, UI button or passing host test is not evidence of complete OS support. Hardware claims must name the firmware, board/device, architecture, image and test path.
