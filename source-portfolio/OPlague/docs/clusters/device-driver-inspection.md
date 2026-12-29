# Device, driver and package inspection

[Documentation home](../README.md) · [Information architecture](../INFORMATION_ARCHITECTURE.md)

Windows device discovery, driver metadata, compatibility, package inspection and managed lifecycle contracts.

This hub is the topic-level entry point. Treat the linked contracts as authoritative for supported inputs, trust decisions, data handling and implementation maturity; the index does not expand the product's permissions.

## Documents

- [AUTHENTICODE](../AUTHENTICODE.md)
- [DEVICE COMPATIBILITY GRAPH](../DEVICE_COMPATIBILITY_GRAPH.md)
- [DRIVER TARGET ARCHITECTURE](../DRIVER_TARGET_ARCHITECTURE.md)
- [HARDWARE ID LINT](../HARDWARE_ID_LINT.md)
- [HARDWARE & GAME PERFORMANCE STACK](../HARDWARE_GAME_STACK.md)
- [SNAPSHOT CONTINUITY CADENCE](../SNAPSHOT_CONTINUITY_CADENCE.md)
- [UDRV FORMAT V1](../UDRV_FORMAT_V1.md)

## Navigation rules

- Keep evidence collection, trust evaluation, approval and device mutation as distinct effect stages; route approved changes through the managed transaction executor.
- Follow related links only where the evidence flow or implementation contract is real.
- Update this hub and the central catalog whenever a document is added, moved or retired.
