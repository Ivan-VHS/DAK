# DAK × Reaper native machine stack integration v1

## Ownership and execution model

DAK owns the operating system: boot handoff, kernel privilege boundary, physical and virtual memory, interrupt tables, scheduling, processes, VFS, capabilities, and DABI64 syscall dispatch. Reaper owns source-language semantics, compiler front-end, IR contract, generic instruction selection/register allocation, machine-code emission, object writer and linker. DAK owns the target-specific DABI64 lowering and OS-side ABI/runtime adapters in `native/reaper`.

The canonical CPU target is x86-64 and the canonical user object format is ELF64. The native DAK boot path remains Limine-based. The earlier standalone MBR/BIOS prototype is intentionally not copied into the product boot path: it would create a competing boot chain and bypass the existing boot-info, memory-map and kernel image contracts.

## Integrated build graph

The root CMake graph now includes the scheduler/context and VM subprojects, the native input stack used by the desktop core, native desktop support used by the bounded VFS, AI CPU runtime, Compute Fabric, FinTech money runtime, Data Engineering columnar runtime, DevTools trace runtime, and the Cloud service when SQLite 3.35+ is available. Each component remains a separate target with its own headers and tests.

The Reaper compiler is built from the pinned `ecosystem/Reaper` submodule. The DAK backend uses DABI64 and links to `reaper_core`; no System V prototype compiler is copied into the kernel or substituted for the canonical compiler.

## DABI64 v1

The current ABI contract is defined in `include/dak/abi/dabi64.h`:

- `R10` carries the call-frame pointer;
- `R11` carries the result pointer;
- `RAX` returns the status;
- the caller aligns the stack to 32 bytes before `CALL`;
- ABI data pointers are 16-byte aligned;
- ELF files carry DAK's OSABI marker `0xD5` and the DAK ABI note.

These details are deliberately different from System V AMD64. A binary produced for System V is not a DABI64 application.

## Upper native domains

- **AI/ML:** bounded CPU inference runtime and Compute Fabric provider broker. GPU/CUDA/TensorRT paths remain capability- and hardware-provider-dependent.
- **Cloud:** native HTTP/auth/store/edge service. The root graph adds it only when SQLite 3.35+ is available; absence is reported as a dependency limitation, not faked as a successful Cloud build.
- **FinTech:** exact integer minor-unit money arithmetic, explicit currency/scale validation and checked overflow. This is not a complete bank ledger or regulatory platform.
- **Data Engineering:** the new bounded C11 columnar batch component validates schemas and buffers, supports null bitmaps, integer range selection and checked integer aggregation. It is a native base layer, not yet a complete ETL orchestrator, Parquet engine or Lakehouse.
- **DevTools:** DAK boot-trace diagnostics are a native component; the compiler and debugger remain Reaper-owned. DAK system-program diagnostics remain Reaper source programs under DAK policy.

## Build and test

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The Cloud service additionally requires SQLite development headers/library >= 3.35. QEMU/physical-hardware qualification is separate from host CTest results. Kernel mechanisms are not marked hardware-qualified solely because host contract tests pass.

## Evidence boundary

The manifest `integration/dak-reaper-machine-stack.v1.json` enumerates DAK owners, source files, CMake targets and CTest names. `tools/validate_dak_reaper_stack.py` ensures those links do not drift. The validator does not claim that planned syscalls, hardware drivers, distributed services, AI accelerators or full source-language features are complete.
