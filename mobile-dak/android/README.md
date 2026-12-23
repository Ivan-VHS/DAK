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


## Install Center / OS selector

The native module catalogue includes an **INSTALL CENTER** screen with DAK ANTHEM, current Android and Recovery review choices. It is a local Compose UI state only; the boot manager, device-specific firmware adapter and OS switching path are not connected. Selection does not reboot, unlock, flash or modify partitions. The full desktop/mobile setup surface is in `../installer/`.
