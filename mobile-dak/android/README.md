# DAK ANTHEM Android shell

Native Android companion scaffold (API 26+, target SDK 35), not an Android distribution or kernel port. The desktop counterpart is the native Qt 6 Mora shell.

The app uses Jetpack Compose and JNI to call the shared C11 GlobalState implementation in `../native/`. Current native integrations are Pytyliki CPU topology/memory, bounded Kaskad K3 signed-int64 evaluation, the pure Reaper signed-int64 expression FFI, VentuSample deterministic offline PCM preview and MEMENTO RIFT/Capsule local records.

OPlague exposes a typed, bounded read-only evidence publication API, but the Android content-URI importer and source-digest verification workflow are not yet connected. VentuSample is connected for bounded deterministic offline PCM generation and waveform inspection through native direct-buffer pin/unpin; real-time playback/DAW hosting and live hardware routing are not provided. MEMENTO Pocket stores tasks, memos and alerts in the app-private directory with checksum-validated Capsule persistence; cloud sync, Android notification delivery and advanced thread/lens views are not provided. CPU utilization, sensor temperature, network services and kernel IPC remain unavailable/unknown.

Build with JDK 17, Android SDK 35, NDK 27.2.12479018, CMake 3.22.1 and Gradle 8.9:

```sh
gradle -p mobile-dak/android :app:testDebugUnitTest
gradle -p mobile-dak/android :app:assembleDebug
```

A checked-in Gradle wrapper and dependency verification/lockfiles are still required for fully reproducible local builds. The CI workflow assembles a debug APK; it does not create a production-signed release. The manifest declares HIGH_SAMPLING_RATE_SENSORS for the opt-in CHRONO-SYNAPSE sampling mode. No network, location, microphone, contacts, accessibility-service or device-admin permission is requested.


## On-device OS selector

The native Compose shell includes an **OS SELECTOR** surface. Its choices are loaded from the versioned asset at app startup, and the chosen preferred target is stored locally in Android app preferences. The current choices show the running Android system and DAK ANTHEM as a target that still requires a device-specific port.

The selector is deliberately a preference UI until a model-specific, privileged boot-control provider is integrated and release-qualified. It does not change boot slots, edit bootloader settings, unlock the bootloader, flash firmware or reboot the device. A locally saved preference must never be presented as proof that DAK ANTHEM is installed or will boot.

The PC companion source is maintained in [mobile-os/installer/](../../mobile-os/installer/). Its supported-device matrix and release trust store are currently empty; see that directory's README for exact gates.
