# Duck buddy allocator v1

**Status:** existing bounded allocator; host CMake/CTest contract; not linked into the current Stage 1 image.  
**Implementation:** `foundation/buddy_allocator.c`, `foundation/buddy_allocator.h`  
**Test:** `tests/test_buddy_allocator.c`

## Current contract

The allocator manages a caller-supplied contiguous physical/virtual range of 4 KiB pages, bounded by `DAK_BUDDY_MAX_PAGES`. Per-order bitmaps track free blocks; the metadata is stored in the allocator object outside the managed arena. The allocator splits larger free blocks to satisfy an order request and coalesces free siblings on release.

A C11 atomic spin guard serializes ordinary callers. It is not NMI-safe, and the API is not suitable for interrupt-context allocation. This library does not replace `foundation/frame_allocator.c`, does not create page tables and does not manage arbitrary memory-map extents by itself.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target dak_buddy_allocator_tests --parallel
ctest --test-dir build -R dak-buddy-allocator-host --output-on-failure
```

When `DAK_ENABLE_SANITIZERS=ON`, GCC and Clang builds instrument both the library and test with AddressSanitizer and UndefinedBehaviorSanitizer. Test assertions are kept active in Release builds.

The host test covers split and merge, aligned allocation, use of the returned virtual mapping, accounting conservation, out-of-memory behavior, invalid ranges and double-free/interior-free rejection.

## Stage 1 boundary

The current boot entry and `boot/build-iso.sh` use the Limine memory map and `dakos_frame_allocator` for the active physical-frame path. The buddy library is registered in the host build graph only. Do not describe it as boot-integrated until the kernel entry, boot image source list and QEMU assertions all exercise the real HHDM-backed pool.

Promotion requires explicit memory-map extent selection, reserved/MMIO exclusion, HHDM mapping validation, allocator/page-table ownership rules, IRQ-safe or per-CPU locking, and QEMU evidence. Hardware qualification remains device- and platform-specific.
