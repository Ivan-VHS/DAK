# DAK Upgrade Harness

A small C17 host-side workbench for exercising epoch transitions, bounded rollback,
CRC32C journal integrity, a deterministic heartbeat scheduler and the DAK black /
white / yellow surface primitives.

This is a test harness, not the DAK kernel update path. It does not write disks,
switch boot slots, verify signed system images or activate kernel code. The rollback
journal is an in-memory model whose purpose is to make transition and corruption
behavior reproducible before a durable update provider is connected.

## Build and test

Run from the repository root:

~~~powershell
cmake -S src/dak_upgrade -B build/dak_harness -DBUILD_TESTING=ON
cmake --build build/dak_harness --config Release
ctest --test-dir build/dak_harness -C Release --output-on-failure
~~~

On Windows, the build also produces dak_win32_harness.exe. Run it from the
configuration output directory.

~~~text
Space  switch to the next epoch
R      undo the latest in-memory epoch transition
Esc    close the window
~~~

The harness uses a top-down 32-bit BI_RGB DIB backed by an ARGB8888 software
surface. GDI ignores the alpha byte for BI_RGB; RGB channels are still the exact
#0D0D0D, #FFFFFF and #FFD600 palette values. No blur, gradients or external
rendering libraries are used.

## Contracts

- The rollback log is fixed-capacity, append-only between explicit undo operations,
  CRC32C chained and sequence-monotonic. Undo moves the active head backwards but
  never reuses sequence numbers.
  CRC32C detects accidental corruption; it is not a signature, authenticity proof,
  or protection against an attacker who can deliberately recompute the chain.
- A failed validation or full journal leaves the active epoch unchanged.
- The scheduler is a deterministic host-side tick model. budget_us is metadata;
  it is not a claim of real-time enforcement or a measured execution budget.
- The guard validates caller-owned pointer arithmetic, size and alignment. It does
  not prove that an arbitrary address is mapped or that page protections permit access.
- Surface drawing clips rectangles to the target and never writes row padding.

## Acceptance checks

The C contract test covers CRC32C known vectors, epoch switch/undo/re-commit,
sequence monotonicity, journal corruption, empty rollback, capacity exhaustion,
epoch overflow, scheduler coalescing, memory span rejection and clipped 2px frames.
