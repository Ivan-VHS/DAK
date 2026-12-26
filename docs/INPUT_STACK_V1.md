# DAK Native Input Stack v1

## Scope

One OS input contract feeds Mora and first-party applications. The contract is
transport-neutral: hardware adapters decode device reports, then publish
bounded events through the shared desktop input queue.

## Implemented in this slice

- A bounded, allocation-free C11 event queue for key, pointer movement,
  pointer buttons, scroll, touch, gamepad buttons and gamepad axes.
- USB HID boot-protocol keyboard decoding, including modifier transitions,
  key press/release edges, duplicate rejection and ErrorRollOver handling.
- USB HID boot-protocol mouse decoding for button edges, relative X/Y motion
  and an optional wheel byte.
- A bounded HID report-descriptor parser for one Generic Desktop joystick or
  gamepad application collection, variable button fields and signed/unsigned
  X/Y/Z/Rx/Ry/Rz-style axes. The parser rejects unsupported multi-report-ID
  layouts; transport code must strip and demultiplex a Report ID prefix before
  passing a report to the decoder.
- Gamepad state-change events with signed Q15 axis normalization, descriptor
  usage codes and queue-capacity preflight.
- Bluetooth HCI event and ACL/L2CAP frame validation, classic HID PSM request
  classification, fixed ATT/SMP channel classification and ATT notification
  extraction for a caller-provided HID report mapping.

## Boundaries — not yet hardware-complete

This slice does not make the following claims:

1. **USB controller:** xHCI reset/startup, command/event/transfer rings,
   root-hub enumeration, descriptor requests, endpoint scheduling, interrupt
   delivery, DMA and disconnect/hotplug recovery are still required.
2. **HID transport:** kernel USB interface binding, boot-protocol negotiation,
   endpoint polling and Report ID demultiplexing are not yet connected to the
   decoders.
3. **Bluetooth radio:** USB HCI/UART transport, controller bring-up, inquiry or
   LE scanning, connection lifecycle, pairing, SMP security, dynamic L2CAP
   channel management and HID-over-GATT service/report-map discovery remain
   unimplemented. ATT notifications can be parsed once a trusted transport
   and report mapping already exist.
4. **Legacy PS/2:** 8042 controller initialization, scan-code set handling,
   mouse packet transport and IRQ routing are not implemented by this slice.
5. **Desktop integration:** the native kernel/service event bridge, per-device
   capability checks, focus routing, pointer acceleration, settings UI and Mora
   hotplug presentation still need integration.

Existing USB/HID and xHCI code recognizes and validates descriptors/capability
snapshots. That discovery metadata is not a working controller or device
transport. The source remains truthful about this distinction.

## Build and tests

The root project exposes `dak_input_stack` and two CTest tests:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build -R 'dak-(hid|bluetooth)-input' --output-on-failure
```

Both tests keep assertions enabled in Release builds. The focused test suite
also passes AddressSanitizer and UndefinedBehaviorSanitizer in the host
validation harness. This is host protocol-core evidence, not a physical-device
qualification or a booted-kernel integration result.
