# Executable sensor and replica evidence v1

**State:** Rust evidence modules and unit tests are committed to the integration branch. Run the workspace CI before treating the implementation as accepted.

## Implemented

- `crates/oplague-core/src/preservation.rs` — compares provider-supplied replica digest and byte-size evidence; distinguishes Verified, Mismatch and Indeterminate; counts distinct verified failure domains.
- `crates/oplague-core/src/sensors.rs` — normalizes read-only sensor evidence across climate, thermal, water, phase-transition, material, light, infrared, acoustic and facility domains; checks identity, time, declared value bounds, quality, provider state and calibration.
- The adapter access enum makes write-capable device adapters fail closed. No command is issued by these APIs.

## Verification

```sh
cargo test -p oplague-core preservation
cargo test -p oplague-core sensors
```

## Boundaries

The modules evaluate observations already supplied by an OS or instrument provider; they do not enumerate physical devices by themselves, access registers, install drivers, flash firmware, repair disks, calibrate instruments or actuate laboratory/cryogenic equipment. A SHA-256 match is fixity evidence, not a signature or authenticity statement. Sensor readiness is not a safety certification.
