# DAK Mobile — portable kernel core slice

This directory is the first executable C11 host-testable slice of the DAK Mobile
architecture specification. It does **not** claim to be a bootable mobile OS,
board support package, or replacement for Android firmware.

Implemented contracts:

- caller-owned bounded arena (alignment, mark/rewind, optional zeroing);
- fixed-size SPSC IPC ring with release/acquire publication and explicit full/empty;
- fixed caller-owned capability table with rights checks and generation-bearing handles;
- side-effect-free hardware snapshot inspector with validated inputs and overflow-safe
  exact RAM utilization in permille;
- stable status names and a standalone strict CMake test target.

No function allocates from the heap, accesses hardware, starts threads, or changes the
input snapshot. The SPSC ring requires exactly one producer and one consumer; use a
separate ring per direction or add a proven MPSC primitive only when the scheduler
and interrupt ownership model are specified.

## Host verification

```sh
cmake -S mobile-dak/native/core -B build/dak-mobile-core -DDAK_MOBILE_CORE_SANITIZERS=ON
cmake --build build/dak-mobile-core --parallel
ctest --test-dir build/dak-mobile-core --output-on-failure
```

## Integration boundary

The module is isolated from the existing DAK shell/session and adapter libraries so it
can be built and fuzzed independently. Integration with the current native host,
ARM64 exception/MMU path, DTB/BootInfo, scheduler and verified boot must be staged
against actual board/firmware contracts; no device-specific register or boot claim is
made here.
