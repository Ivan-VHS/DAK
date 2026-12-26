# Duck PCI Inventory v1

**Target:** `dak_pci_inventory`  
**ABI:** `include/dak/drivers/pci_inventory.h`  
**Implementation:** `native/drivers/pci_inventory.c`  
**Test:** `dak-pci-inventory`

## Executable behavior

The inventory library performs bounded enumeration through a platform-supplied 32-bit configuration-space reader:

- Scans one PCI segment, starting from an explicitly supplied root bus.
- Reads function 0 first and checks the multifunction header bit before scanning additional functions.
- Records BDF identity, vendor/device ID, class/subclass/programming interface, revision, header type, interrupt line/pin, subsystem IDs and raw BAR values.
- Traverses PCI-to-PCI bridges through secondary-bus numbers with a visited-bus set.
- Parses standard capability linked lists for conventional PCI and PCI-to-PCI bridge header layouts.
- Detects malformed capability pointers, unaligned offsets, repeated/cyclic links and bounded-capacity exhaustion.
- Parses PCI Express extended capability chains after a PCI Express standard capability is present; rejects out-of-range, unaligned and cyclic links.
- Exposes lookup by vendor/device ID or class/subclass.

All arrays have fixed capacities. The implementation does not allocate memory and fails closed on provider errors or malformed capability chains. An enumeration error clears the published device count rather than presenting a partial inventory as complete.

## Privilege and hardware boundary

The configuration-space reader is an injected platform provider. Production wiring must source it from a kernel-owned PCI configuration mechanism (ECAM/MCFG or a separately qualified legacy provider); a user process must not receive raw configuration-space or port-I/O authority.

This library only inventories device identity and metadata:

- It does **not** size BARs by writing all-ones patterns.
- It does **not** map BARs or MMIO windows.
- It does **not** enable bus mastering, allocate DMA buffers, configure interrupts or reset devices.
- It does **not** load a driver or execute vendor firmware.
- It does **not** claim that NVMe, xHCI, GPU or any device-specific driver is implemented.

The next driver layer must bind an explicit supported device ID/revision to a reviewed driver, validate BAR resource sizes, reserve MMIO ranges, configure interrupt routing, establish DMA/IOMMU ownership, enforce reset/timeout behavior and pass device-specific QEMU plus physical-hardware tests.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build --target dak_pci_inventory_tests --parallel
ctest --test-dir build -R "^dak-pci-inventory$" --output-on-failure
```

The fake configuration-space provider tests root/bridge traversal, multifunction enumeration, BAR metadata, standard and extended capability parsing, cycles, provider errors and lookup behavior. These host tests qualify parser logic only, not a physical PCI host bridge.
