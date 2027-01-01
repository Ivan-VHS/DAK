# KREMNIY v1 quick start

KREMNIY is the hardware-oriented declarative `.ptl` profile of Pytyliki Lang. The current frontend validates the documented subset; it does not map memory, access devices, register IRQs, submit DMA or install drivers.

## Build and test

On an x86-64 Linux host with a C11 compiler, CMake and the standard ELF inspection tools:

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Validate a `.ptl` file

```sh
./build/pytyliki-kremniy --check conformance/kremniy/v1/valid/natural-struct.ptl
./build/pytyliki-kremniy --check conformance/kremniy/v1/valid/hardware-contracts.ptl
```

The CLI reports type, contract, region, IRQ and barrier counts. Invalid layouts return the stable `PYT-LAYOUT-*` code; invalid source/resource declarations return `KREMNIY-*`.

## Emit and inspect the ELF64 probe

```sh
./build/pytyliki-elf64 --output build/kremniy-probe.o
readelf -h -S -s -r build/kremniy-probe.o
objdump -dr build/kremniy-probe.o
sha256sum build/kremniy-probe.o
```

The writer emits a fixed six-byte x86-64 function in a deterministic ELF64 ET_REL object. It is a format/section/symbol probe, not code generated from `.ptl`; it currently has no relocations.

## Safety boundary

- `phys`, `virt`, `mmio`, `port` and `dma` are distinct declared address domains.
- Parser validation is bounded, read-only and uses caller-owned/fixed storage.
- Validation does not perform privileged operations or acquire capabilities.
- DAK must revalidate address ownership, range, permissions, device identity, alignment and lifecycle state immediately before any hardware operation.

## Extend the conformance suite

Add positive and negative `.ptl` fixtures under `conformance/kremniy/v1/`, register them in `manifest.json`, and assert the exact error code in `.github/workflows/pytyliki-kremniy-conformance.yml`. A negative fixture is not complete if it merely fails; it must fail for the specified stable diagnostic.

The current parser is an implemented subset, not complete `.ptl` v1 language conformance. The remaining grammar, AST/SourceMap, transitive effect analysis, Reaper adapter and source-integrated ELF64 backend remain explicit gates.
