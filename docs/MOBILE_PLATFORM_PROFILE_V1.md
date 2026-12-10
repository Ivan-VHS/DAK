# Mobile Platform Profile v1

## Product boundary

DAK ANTHEM is the touch-first mobile companion and shell surface for the DAK repository. The operating system itself is named Duck. The Android target and PWA are separate delivery surfaces; neither should be presented as a bootable mobile OS or a privileged system shell.

## Verified implementation baseline

- Mobile PWA shell and installable web manifest exist under `mobile-dak/`.
- Android application exists under `mobile-dak/android/`, using Kotlin/Compose and a C11 native continuum library.
- The Android native build links selected repository modules, including Pytyliki processor primitives, Kaskad K3, Reaper FFI and VentuSample offline DSP adapters.
- The current Android target is configured for API 26+ and arm64-v8a / x86_64.
- The mobile workflow builds and tests a debug APK, but its push trigger was limited to the integration branch.
- The release workflow requires protected signing secrets. No signed current mobile release is claimed.

## Strengthening priorities

1. Keep Android debug build, unit tests, native CTest and sanitizer checks on main and feature branches.
2. Keep PWA and Android host capabilities separated; unsupported privileged actions stay disabled.
3. Treat battery, thermal and processor readings as device-sourced values with explicit unknown/stale states.
4. Enforce lifecycle-safe background work, bounded native buffers, cancellation and UI-thread handoff.
5. Maintain keyboard, touch, optional stylus, screen-reader, high-contrast, reduced-motion and large-text parity.
6. Keep user-selected documents behind scoped Android URI permissions; do not add broad storage access.
7. Validate arm64-v8a and x86_64 independently; do not infer device readiness from a host CMake build.

## Build and release gates

- Debug: Android unit tests + C11 native tests + ASan/UBSan + PWA contract tests.
- Candidate: successful CI artifact from the exact commit, emulator smoke test, install/launch/resume test, checksum and SBOM/dependency inventory.
- Signed release: protected keystore secrets, verified signing identity, AAB and APK outputs, build provenance attestation and tested upgrade path.
- Stable release: documented device/API support, privacy review, crash-free smoke evidence and rollback path.

## Not claimed

The Android app is not a Duck ROM, kernel, root shell, device manager or general-purpose command executor. The PWA is not a native system service. Release signing is not considered available until all protected secrets are present and verified.
