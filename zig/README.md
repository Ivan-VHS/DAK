# Duck Zig boot/memory boundary

An allocation-free Zig helper validates half-open physical address extents before
boot and memory-map consumers use them. It does not own page tables, physical
memory management, boot protocols or the kernel's canonical C11 structures.

Compiler: Zig 0.17.1 (stable). Build and test with `zig fmt --check build.zig
src/root.zig`, `zig build test` and `zig build`. The static archive is in
`zig-out/lib`; the stable C declaration is in
`include/ivhs_duck_zig.h`.

ABI v1 status: 0 valid, 1 empty extent, 2 out of range. The caller remains
responsible for mapping and dereferencing the physical memory.
