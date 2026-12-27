# Mobile Platform Profile v1

## Product boundary

VentuSample is an offline audio-sample and DSP engine with an optional Qt desktop workstation. The mobile deliverable should begin as a static native core for Android/iOS hosts, not as a real-time DAW or VST/AU host.

## Verified implementation baseline

- C11 DSP primitives and a C++20 `ventusample_core` static library are defined in CMake.
- The desktop Qt Widgets target is optional and can be disabled with `VENTU_BUILD_DESKTOP=OFF`.
- The DAK Android native integration already configures the VentuSample project with the desktop and test targets disabled and links its core/DSP adapters.
- Audio generation and rendering are offline and bounded; no mobile audio host is claimed.
- Existing source preview has no current mobile binary artifacts.

## Strengthening priorities

1. Keep the C11 DSP boundary portable and maintain a narrow C ABI for native hosts.
2. Build the core with Android NDK for arm64-v8a without Qt.
3. Build the same core for iOS arm64 using the Apple toolchain.
4. Bound peak memory, sample duration, channel count and cancellation behavior on mobile.
5. Keep rendering off the UI thread and return immutable preview results.
6. Verify PCM format, deterministic seeds, sample hashes and export integrity on device.
7. Do not claim real-time playback, plugin hosting or cloud rendering until separately implemented and measured.

## Build and release gates

- Android/iOS static-core build artifacts from the same commit.
- Deterministic DSP unit tests on host plus target compile checks.
- Device smoke test for bounded offline render, interruption, suspend/resume and export.
- Release only with signed host application, ABI documentation, dependency inventory and checksums.

## Not claimed

Static library artifacts are integration components, not installable mobile applications. They should be labelled as such.
