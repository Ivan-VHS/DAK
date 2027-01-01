# Shared components and cross-product contracts

The shared layer exists to keep the two products interoperable without merging their implementations.

## Allowed shared content

- Versioned cross-product ABI and message contracts.
- Architecture-neutral utility libraries with no desktop UI, mobile UI, device, boot or vendor dependencies.
- Serialization, identity, crypto or storage primitives only when ownership, threat model, tests and compatibility are explicit.
- Thin adapters that implement a published contract without transferring product ownership.

New reusable source code should be placed under `src/shared/`. Product-specific code remains in the owning product tree. Shared code must not import private files from either product.

## Legacy coupling recorded on 2027-01-01

`src/desktop-native/CMakeLists.txt` currently adds `src/mobile-dak/native` as a CMake subdirectory and links the desktop targets to `dak_continuum_state` and `dak_ventusample_adapter`.

This is a real cross-product build edge, not the desired end state. It is recorded here so it is visible and cannot silently grow. New dependencies from DAK OS into the DAK Anthem source tree are prohibited. The reusable parts of this legacy subtree must be audited and moved into `src/shared/` (or replaced by a versioned adapter) before the build graphs can be called fully independent. Anthem-only JNI, visual, device and mobile lifecycle code must remain in DAK Anthem.

## Admission rules

1. A proposed shared module has one named maintainer and one canonical source location.
2. It has a versioned public header/schema, explicit error and compatibility rules, and tests independent of both product shells.
3. It has no implicit host, device, desktop, mobile, radio, sensor or UI side effects.
4. Both product lanes build and test the shared module.
5. A breaking contract change is reviewed against both products before merge.

See [product-boundary.v1.json](contracts/product-boundary.v1.json) for the machine-readable policy and the currently recorded legacy edge.
