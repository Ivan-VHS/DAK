# DAK ANTHEM Native Continuum v1

**Status:** native vertical slice implemented; Android companion includes bounded repository adapters and the MEMENTO Pocket integration.  
**Product:** DAK ANTHEM (Android companion)  
**Desktop surface:** Mora native desktop  
**Shared implementation:** `mobile-dak/native/`

## 1. What is implemented

The mobile and desktop clients consume the same versioned C ABI:

- fixed-width `dak_global_state_v1` records; the ABI contains no process pointers;
- separate provider snapshots for processor, audio metadata, K3 math, inspection evidence, policy and device context;
- explicit provider status and per-field validity masks (`unknown` is not encoded as zero);
- an immutable double-buffered snapshot store with pinned read-only views;
- a bounded 16-entry event journal with monotonic sequence numbers and dropped-history reporting;
- K3-driven layout depth and form-factor policy;
- a derived visual-work budget based on available CPU samples, thermal state and battery state;
- a runtime ABI layout descriptor so clients do not guess C struct offsets.

The same C11 library is linked into:
- the native Android JNI library for DAK ANTHEM;
- the Qt 6/C++20 native desktop shell for Mora.

This is a shared implementation and contract, not two copied layout algorithms.

## 2. Current live providers

### Pytyliki processor snapshot

The C adapter calls the public `pl_processor_scan` API from the pinned DAK source copy of Pytyliki. It publishes fields actually reported by that provider:

- logical processor count;
- physical and available system memory, where the OS provider reports them.

The adapter does **not** run benchmarks in the UI path. It does not currently receive a sampled CPU utilization percentage or a temperature sensor value, so those validity bits stay clear.

### Kaskad K3 integer evaluation

The bounded C11 K3 parser/formatter is sourced from the Pytyliki port of Kaskad's canonical integer semantics. It retains the stated source revision and Apache-2.0 license notice in `native/third_party/pytyliki-k3/`.

Supported domain:

- radix 1000 and strict canonical K3 integer notation;
- signed `int64` exact evaluation;
- strict rejection of noncanonical words;
- overflow detection;
- canonical formatting and a derived depth.

This is not arbitrary precision and is not a proof assistant or a replacement for the full Kaskad mathematical corpus. The canonical word must round-trip exactly before the value is published.


### Reaper signed-i64 expression evaluator

The native adapter uses the existing `reaper_ffi` C17 ABI target and calls `reaper_v1_eval_i64`. The supported path lexes and parses one pure arithmetic expression, constructs typed i64 IR, verifies the IR and executes it with checked arithmetic. Successful results are appended to the GlobalState event journal with the Reaper provider identity.

The Android workbench enforces a 4096-byte input limit even though the underlying Reaper ABI accepts up to 1 MiB. Syntax errors, unsupported expression nodes, division by zero and integer overflow are surfaced as errors; the output value is left unchanged on failure.

This is a bounded pure-expression slice. It is not a general `.rpr` runtime, does not perform file/network/process effects and does not imply that the Reaper native compiler is feature-equivalent to the reference runtime.


### OPlague read-only evidence summary

The native C11 repository adapter accepts a typed summary derived from OPlague's oplage.device-snapshot.v1 schema. It bounds the device/package counts, checks that device status categories reconcile with the total, rejects impossible class/identity and valid-package counts, and publishes the source digest, inspected-byte total and item count into the GlobalState evidence slot.

This adapter is deliberately not a JSON parser, content-URI reader or signature verifier. A platform importer must validate the OPlague schema, require source.mode = read_only, validate/recompute the source digest according to the producer contract, and only then call the typed ABI. The digest is provenance/integrity metadata, not proof of publisher identity or package safety. The adapter never installs, loads, extracts or executes driver content.


## 3. Snapshot ownership and zero-copy boundary

`dak_global_state_acquire` pins one immutable native snapshot. JNI exposes that exact snapshot through `NewDirectByteBuffer`. Kotlin reads it as a read-only, native-endian view and releases the pin in a `finally` block.

This avoids JSON serialization and a second byte-buffer allocation for each read of the shared state record. The UI maps selected scalar fields into an immutable Kotlin data class for Compose.

**Important boundary:** this is process-local shared state inside each client process. The current DAK Stage-1 kernel does not yet provide the user-process address spaces, kernel-backed shared-memory objects, authenticated DABI64 IPC endpoint or capability transport required for kernel-mediated cross-process zero-copy. Mora and DAK ANTHEM each instantiate their own store. No kernel IPC completion is claimed.

VentuSample is now connected through a bounded offline preview adapter. It calls the existing `ventu::render` and `ventu::measure` C++20 APIs. PCM is retained in a native process-local registry behind an opaque token and generation. JNI can pin a read-only direct ByteBuffer view; the Kotlin client samples a small waveform representation and releases the pin, while the PCM remains native-owned until the preview is retired. GlobalState contains only format, level, frame count and buffer identity—not a raw pointer or copied PCM array.

This is deterministic offline preview generation. It is not a real-time audio callback, DAW host, VST/AU host, live hardware audio route or GPU renderer.


### MEMENTO RIFT / Capsule Pocket

The Android app links the upstream C11 RIFT and Capsule v1 sources from MEMENTO (pinned to `ce6f4eac4855f04ec2aea53fbaa806858837c113fbb79c1d02c549b0987c630c`). The native Compose workbench can create and list task, memo and alert records, set priority and a relative deadline, and apply the supported active/archive/crystallized transitions.

The Capsule file lives in the Android app-private files directory. Each write uses the upstream temporary-file, durable-flush, checksum and replace path; reads reject corrupt or unsupported workspace data instead of silently presenting an empty workspace. A process-local native mutex serializes mobile store operations.

This is local persistence, not a full MEMENTO client: cloud sync, push notification delivery, cross-device conflict handling, advanced thread/lens views and encrypted backup are not included. The Android sandbox protects app-private files; Capsule's CRC is an integrity check, not encryption.

## 4. Adaptive layout and rendering policy

The device adapter supplies display size, density, keyboard/pointer presence, external-display status, battery, thermal status and reduced-motion preference when available.

The native policy derives a form factor and a bounded K3 expansion depth. Current defaults are:

| Form factor | Grid columns | Expanded K3 depth | Minimum target |
|---|---:|---:|---:|
| Phone | 2 | 1 | 48 dp |
| Tablet | 3 | 2 | 44 dp |
| Desktop | 4 | 4 | 36 dp |

The renderer budget is a policy hint, not a hardware clock or system power-control API. It cannot change CPU frequency, disable cores, or rewrite application quality itself. CPU utilization is only applied when a provider actually publishes it. Thermal and low-battery restrictions lower the visual complexity/frame-rate budget conservatively.

## 5. Build and test

Native host build:

```sh
cmake -S mobile-dak/native -B build/dak-continuum \\
  -DCMAKE_BUILD_TYPE=Debug \\
  -DDAK_CONTINUUM_BUILD_TESTS=ON
cmake --build build/dak-continuum --parallel
ctest --test-dir build/dak-continuum --output-on-failure
```

Android build:

```sh
gradle -p mobile-dak/android :app:testDebugUnitTest
gradle -p mobile-dak/android :app:assembleDebug
```

The `DAK ANTHEM Mobile` workflow runs native CTest, an ASan/UBSan build, Android debug assembly and the existing web-contract validation. A configured or queued workflow is not a passing run; the exact Actions result is authoritative.

Mora desktop build still requires the Qt 6.4+ SDK and host-platform dependencies documented by `desktop-native/CMakeLists.txt`.

The Android project currently uses Gradle 8.9 provisioned by CI. No Gradle Wrapper JAR or dependency-verification lockfiles are checked in yet, so this is not a fully self-contained/reproducible Gradle toolchain.

## 6. Explicitly not complete

The following are not claimed as connected production services by this vertical slice:

- kernel-owned cross-process shared memory, DABI64 IPC and capability enforcement;
- general Reaper UI-Gen, full native `.rpr` compiler parity or arbitrary source execution;
- live CPU load and sensor temperature sampling;
- VentuSample real-time callback, DAW/VST/AU host, Metal/Vulkan renderer or GPU DSP;
- Android OPlague content-URI import, bounded JSON/schema validation and source-digest verification; the typed native summary adapter exists, but the platform importer remains unconnected;
- native package store, signed package installation, update/rollback service;
- mobile network stack, TCP/IP, Bluetooth/Wi-Fi Direct handoff, NAT;
- physical driver loading, physical DMA or physical memory-bus controller;
- RISC-V Android target or complete AArch64/RISC-V DAK kernel boot support.

The OPlague typed summary adapter is implemented with native boundary tests; it does not complete the Android file-import path. Adapter contracts are not implementation evidence. New providers must use the public APIs of their owning repositories, preserve provenance and validity status, and add boundary tests before their status changes from unknown/not-connected.
