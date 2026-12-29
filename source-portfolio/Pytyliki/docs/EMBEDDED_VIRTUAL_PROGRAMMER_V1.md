# Virtual MCU programmer v1

**Status:** implemented C11 virtual target and unit tests; no physical programmer transport is included.

The virtual programmer gives Embedded C projects a deterministic target for testing image deployment logic before a hardware adapter exists. It operates only on a caller-owned memory buffer. It does not open USB/JTAG/SWD ports, map physical addresses, change device settings or write firmware to a chip.

## Flash model

- Initialization fills the supplied storage with the erased value `0xFF`.
- Capacity must be an exact multiple of the sector size. A sector must contain a whole number of pages.
- Erase ranges must start on a sector boundary and cover whole sectors.
- Program operations cannot cross a page boundary.
- Flash programming may clear bits (`1 → 0`); changing a programmed `0` back to `1` requires an erase.
- Protected byte ranges cannot be erased or programmed.
- A write is validated in full before any byte is changed. Failed writes are atomic.
- Read and verification are non-mutating. Verification reports the first mismatch and the total mismatch count.
- The device is a single-writer reference object. Callers must serialize concurrent access.

## C API

Include `virtual_programmer.h`. The target and its storage are owned by the caller.

```c
#include "virtual_programmer.h"

#include <stdint.h>

static uint8_t flash[64u * 1024u];
static pl_vprog_device target;

int main(void) {
    const uint8_t image[] = {0x10u, 0x20u, 0x30u, 0x40u};
    pl_vprog_report written;
    pl_vprog_report verified;

    if (pl_vprog_init(&target, flash, sizeof(flash), 256u, 4096u) != PL_VPROG_OK)
        return 1;
    if (pl_vprog_protect(&target, 0u, 1024u) != PL_VPROG_OK)
        return 1;

    if (pl_vprog_erase(&target, 4096u, 4096u).status != PL_VPROG_OK)
        return 1;
    written = pl_vprog_write(&target, 4096u, image, sizeof(image));
    if (written.status != PL_VPROG_OK)
        return 1;

    verified = pl_vprog_verify(&target, 4096u, image, sizeof(image));
    return verified.status == PL_VPROG_OK ? 0 : 1;
}
```

The API returns explicit status values for invalid geometry, out-of-range access, misaligned erase, page crossing, protected regions, missing erase cycles and verification mismatch. The revision counter changes when memory contents or protection policy changes.

## Build and tests

The module is part of `pytyliki_core`; the CTest target is `embedded-virtual-programmer-tests`.

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure -R embedded-virtual-programmer
```

Tests cover erased initialization, geometry validation, page-bounded writes, the Flash bit-transition rule, all-or-nothing rejection, protected ranges, sector erase alignment, read-back verification, mismatch reporting and out-of-range access.

## Next boundaries

This v1 does not parse Intel HEX, BIN or ELF, infer MCU memory maps, modify fuses/Option Bytes, run RTT/SWO/UART sessions or access physical hardware. Those require target descriptors, format parsers, a virtual debug transport and separately qualified physical adapters. Firmware writes to real devices must never be inferred from this simulator's success.
