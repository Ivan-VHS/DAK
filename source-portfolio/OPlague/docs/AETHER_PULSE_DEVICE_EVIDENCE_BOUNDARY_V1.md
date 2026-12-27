# AETHER-PULSE device evidence boundary — OPlague integration v1

**Status:** scope declaration; no AETHER-PULSE adapter is implemented  
**OPlague responsibility:** read-only device inventory and capability evidence  
**AETHER-PULSE owner:** [DAK](https://github.com/Ivan-VHS/DAK/blob/main/docs/AETHER_PULSE_ARCHITECTURE_V1.md)

## Boundary

OPlague remains a device and driver evidence workbench. Its current hardware crate performs read-only inventory; its environmental sensor evidence profile describes device/provider claims and calibration metadata. Neither feature is a continuous telemetry source or a privileged hardware-control plane.

AETHER-PULSE does not call OPlague to infer human occupancy or physical proximity. OPlague does not acquire Wi-Fi CSI, passive RF phase data, microphone input, acoustic spectra, magnetometer movement, camera, location or raw hardware timer values for AETHER-PULSE.

## Permitted contribution

A future caller may ask OPlague for a bounded, read-only inventory descriptor that indicates whether a documented OS provider or device family is present. The descriptor is evidence of availability only; it does not prove the sensor is operational, calibrated, exposed to a user-mode application or authorized for continuous collection.

AETHER-PULSE's own DAK-owned adapter must independently use a documented, user-mode OS API and obey permissions, collection toggles and platform lifecycle rules. Missing support is represented as unavailable.

## Prohibited work in this integration

- no driver installation, update, activation or configuration;
- no kernel module, NDIS hook, interrupt interception or MMIO/DMA access;
- no continuous polling, sensor activation or background device session;
- no conversion of vendor metadata, hardware IDs or driver matches into a permission grant;
- no person-presence, proximity, behavior or cognitive-state classifier.

The existing OPlague read-only inspection boundary and `forbid(unsafe_code)` hardware crate posture remain unchanged. An AETHER-PULSE implementation must not weaken them.

## Maturity

This note defines a repository boundary only. No AETHER-PULSE code, platform collector or binary is shipped by OPlague.

