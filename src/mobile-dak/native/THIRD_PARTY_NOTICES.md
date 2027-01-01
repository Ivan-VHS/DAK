# Native continuum third-party notices

## Pytyliki processor provider

The native continuum builds the public C processor-inspection API from the DAK source copy under `projects/pytyliki/src/`:

- `core.c`
- `processor.c`
- `core.h`
- `processor.h`

These files remain owned by the Pytyliki project and retain their source repository notices and license terms. The DAK adapter uses `pl_processor_scan` without invoking benchmark workloads.

## Kaskad K3 bounded native port

The files under `third_party/pytyliki-k3/` are the bounded C11 K3 implementation sourced from `Ivan-VHS/Pytyliki`:

- `k3.c`
- `k3.h`
- `LICENSE`

The source identifies Kaskad commit `4bdd61024e8f719222d1cda4651294b9e16c23ec` as the mathematical source revision and explicitly bounds the native implementation to checked signed `int64` arithmetic. The accompanying Apache-2.0 license text is retained beside the copied source. The full arbitrary-precision Kaskad reference implementation is not included in this mobile native target.


## MEMENTO RIFT and Capsule v1

The Android MEMENTO Pocket links the upstream C11 RIFT record model and Capsule v1 persistence from `Ivan-VHS/MEMENTO`.

- Upstream repository revision: `ce6f4eac4855f04ec2aea53fbaa806858837c113fbb79c1d02c549b0987c630c`
- Source files: `rift.c`, `capsule.c`, and `include/memento/rift.h`
- Upstream source blob identifiers:
  - `rift.c`: `36280403dfeaa888d30780b177f5c3001079206a0b6e2b99a805b9d465e1b8ef`
  - `capsule.c`: `20900b300d51a1aaaf0b0b2147df73683d59ac63848cc1b622ae29bf5c46588e`
  - `rift.h`: `b52d0b37a9873cb5f80f62b3dc12009acdb039f0d22f409184a4d4bdf7063c4d`
- The upstream Apache License 2.0 text is retained at `third_party/memento-rift/LICENSE`.
- The vendored upstream C source files are preserved unmodified. Android-specific JNI and Compose integration live outside the upstream source tree.

MEMENTO remains the owner of task, memo and alert semantics. This adapter uses private app storage and local Capsule persistence only; it does not add cloud sync, push delivery or cross-process sharing.
