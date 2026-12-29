# VentuSample Mobile — native offline renderer

Ventu Mobile is an Android-native client for the canonical VentuSample C++20/C11 offline audio engine. It is not a second DSP implementation and does not claim real-time DAW, VST/AU, cloud render, microphone capture or OS-level audio privileges.

## Build (Android SDK + NDK + CMake + JDK 17 + Gradle 8.9)

```sh
gradle -p mobile/android :app:testDebugUnitTest :app:assembleDebug
```

The Android CMake project adds the repository root as a subdirectory with the desktop and core test targets disabled, then links `ventusample_core` to the JNI adapter. The UI invokes a bounded native offline render, receives validated WAV path/metrics, plays the generated file through Android's media player and shares it through an OS chooser. Output stays in the app's private files directory until the user shares it.

## Native render contract

- Supported UI job: 60–190 BPM, 1–8 bars, non-negative integer seed, fixed 44.1 kHz PCM WAV output.
- Uses the existing `ventu::validate`, `ventu::render`, `ventu::measure`, `ventu::writeWave` APIs.
- No network permission, microphone permission, background capture, arbitrary command execution or cloud service.
- Each render is an isolated offline operation; a failed job surfaces an explicit error and never reports a fake success.

## Emulator proof and screenshots

The `ventu-mobile-native.yml` workflow compiles the real C++ engine for Android, installs the debug app on an API 35 emulator, runs the native render instrumentation test and uploads two screenshots from the emulator: initial mobile workstation and completed native WAV render. The test also asserts a non-empty WAV exists in app-private storage. CI screenshots are genuine emulator captures, not generated mockups. They become available as a workflow artifact after the run succeeds.

This is an Android native milestone; iOS/Symbian and cross-platform mobile builds are not claimed by this Android target.
