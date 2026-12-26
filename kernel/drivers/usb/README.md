# Duck USB descriptor foundation

This module provides a bounded, allocation-free C11 parser for standard USB
Device and Configuration descriptor records. It is suitable for host-side
contract tests and for later use by a qualified USB host-controller driver.

## Implemented

- Standard 18-byte Device descriptor decoding with explicit field validation.
- Configuration descriptor framing and \`wTotalLength\` bounds checks.
- Interface and alternate-setting uniqueness checks.
- Per-alternate endpoint count and endpoint-address validation.
- Endpoint transfer type, address, packet-size, transaction and interval checks.
- Bounded descriptor counts and interface/alternate/endpoint tables.
- A non-owning descriptor cursor for class-specific records after structural
  validation.
- Regression coverage for valid descriptors, truncation, malformed lengths,
  duplicate endpoints, invalid endpoint zero, interface-count mismatches and
  invalid packet fields.

## Deliberate boundary

This is **not** a USB host-controller driver and does not claim device support.
It does not initialize xHCI/EHCI/OHCI/UHCI controllers, map controller MMIO,
allocate or map DMA rings, handle USB interrupts, schedule transfers, enumerate
or hot-plug devices, bind HID classes, or implement mass-storage/network/audio
classes. Those require separate driver implementations, an explicit device
and bus-resource contract, target-specific integration, and hardware or QEMU
evidence.

The parser never performs I/O, allocates memory, mutates a device, or executes
class-specific data. Callers must invoke \`dak_usb_parse_configuration\` before
using the descriptor cursor on an untrusted configuration blob.

## Build and test

From the repository root:

\`\`\`sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_usb_descriptor_tests
ctest --test-dir build -R dak-usb-descriptor-contracts --output-on-failure
\`\`\`
