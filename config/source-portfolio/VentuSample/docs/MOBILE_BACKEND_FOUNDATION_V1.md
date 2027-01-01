# Mobile Backend Foundation — VentuSample

## Product and authority
VentuSample remains a deterministic offline audio workstation/core, not a real-time DAW, VST/AU host or cloud audio engine. The existing C11/C++20 engine, seed derivation, validation, audio metrics, WAV writer and versioned pack manifests remain the single source of DSP truth.

## Native mobile implementation
The Android app lives in `mobile/android/`. Its Kotlin/Compose UI is a mobile client; `mobile/android/app/src/main/cpp/ventu_mobile_service.*` is the native service boundary; JNI is transport glue only. The service calls the canonical `ventu::validate`, `ventu::render`, `ventu::measure` and `ventu::writeWave` APIs. No parallel mobile synthesis implementation is introduced.

The native job contract is deliberately bounded: 60–190 BPM, 1–8 bars per render, non-negative deterministic seed, fixed 44.1 kHz stereo output, one variation per job and a 64 MiB output guard. Render artifacts are app-private until the user explicitly exports them. The app plays the rendered file using Android's media player and hands export to the OS chooser via a scoped FileProvider.

## Privacy and security
- No INTERNET, RECORD_AUDIO, telemetry or background capture permission is requested.
- No arbitrary command execution, dynamic library loading, root shell, driver installation or hardware write capability.
- Native request validation is performed before rendering; failures return explicit errors and never synthesize a successful receipt.
- Mobile renderer is offline and local. Optional authenticated sync is not part of this implementation.

## Build, test and screenshot evidence
See [mobile Android build](../mobile/android/README.md). Workflow `VentuSample Native Mobile` builds the JNI-linked engine and app, runs JVM bounds tests and an API 35 emulator instrumentation test. The instrumentation test requests a real offline render, verifies a non-empty WAV in private storage and captures:
- `ventu-mobile-home.png`
- `ventu-mobile-render-complete.png`

These are genuine emulator screenshots uploaded as a GitHub Actions artifact after the workflow succeeds. The current PR's CI status must be checked before describing the native APK or screenshots as verified.

## Platform boundary
This PR implements the Android native target only. iOS, Symbian, a mobile ROM/firmware and real-time audio are not claimed. Release signing, SBOM/provenance, physical-device qualification and public release remain separate gates.
