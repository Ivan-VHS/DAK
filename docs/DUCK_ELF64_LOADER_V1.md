# Duck Static ELF64 Loader v1

**Target:** `dak_elf64_loader`  
**ABI:** `include/dak/process/elf64_loader.h`  
**Implementation:** `native/process/elf64_loader.c`  
**Test:** `dak-elf64-loader`

## Executable behavior

The host-testable validator accepts a narrow static executable profile:

- ELF64, little-endian, current version, x86_64 machine ID and ET_EXEC.
- Exact ELF header and program-header sizes, bounded program-header table and no more than 64 entries.
- PT_LOAD file ranges inside the supplied image; file size cannot exceed memory size.
- Virtual ranges remain inside the configured lower canonical user range and total image memory is capped at 256 MiB.
- Power-of-two alignment and ELF offset/address congruence.
- Read permission is required; unknown permission bits and writable+executable segments are rejected.
- Virtual segment ranges may not overlap; entry point must lie inside an executable PT_LOAD segment.
- Dynamic, interpreter and TLS segments are rejected. No runtime linker or relocation processing is implied.

The load API first validates the complete image and constructs an immutable load plan. It then calls a supplied address-space provider in this order: begin transaction, map all segments, copy file-backed bytes, zero each segment's BSS tail, and commit. Any callback failure requests rollback and returns a distinct callback-failed status.

## Kernel integration boundary

This library does not allocate page tables, pin frames, create a process, build argv/envp or the user stack, set up TLS, execute the privilege-transition assembly, install a DABI64 syscall frame or schedule a Ring 3 thread. The callback provider must enforce page permissions, canonical mappings, user/supervisor isolation, TLB invalidation, quotas and rollback. Entry into user mode remains a separate reviewed kernel mechanism.

The current supported format is intentionally smaller than general ELF64: no ET_DYN/PIE, PT_INTERP, dynamic dependencies, relocations, shared libraries, TLS or executable W+X pages.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_elf64_loader_tests --parallel
ctest --test-dir build -R "^dak-elf64-loader$" --output-on-failure
```

Tests cover valid segments and callback order, BSS zeroing, malformed headers, unsupported class/endianness, file bounds, W^X, virtual overlap, entry admission, alignment and rollback after provider failure.
