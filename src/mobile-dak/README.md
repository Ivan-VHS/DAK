# DAK ANTHEM

Lanthem is the adaptive mobile shell and workspace for the DAK Anthem operating system. Its native JNI layer and the PC's Qt Mora frontend consume the same portable C11 system libraries from `mobile-os/native/` via `mobile-dak/native/`. The phone APK remains a platform shell, not a DAK ROM. See [Unified Desktop and Mobile Platform v1](../docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md) for source ownership and real release gates.

DAK Anthem is the mobile operating-system product. Lanthem is its user-facing shell, currently delivered as an installable PWA reference surface and a native Android companion built with Jetpack Compose and JNI. It is not yet a DAK mobile ROM, kernel session or privileged Android fork.

The shared experience contract is documented in [Mora + Lanthem Unified Experience v1](../docs/MORA_LANTHEM_UNIFIED_EXPERIENCE_V1.md), with machine-readable tokens and surface profiles in [mora-lanthem.v1.json](../design-system/mora-lanthem.v1.json). The installed PWA opens `blackline.html`; both it and `index.html` consume the Lanthem token adapter.

## Run the PWA

Serve the repository root with a static HTTP server:

\`\`\`sh
python -m http.server 8000
\`\`\`

Open `http://<your-host>:8000/mobile-dak/`; HTTPS or localhost is required for service-worker installation. Use the browser's **Add to Home Screen** action to install it.

The generated catalogue contains 33 first-party Mora application entries, nine peer-repository workbenches, internal DAK projects (including Potreby and Entropy Relay) and DAK platform surfaces. It is a discovery and informational surface: browser JavaScript cannot call Android JNI libraries or launch host processes.

## Download center

Open the [DAK / DAK ANTHEM Download Center](installer/) for the supported target catalog, verified release links and browser SHA-256 check. The companion Python CLI is documented in [tools/dak_device_loader.py](../tools/dak_device_loader.py). The center does not flash devices or claim universal phone support.

## Native Android companion

The Android target is under `android/` and uses Jetpack Compose plus a shared native C11/C++20 Continuum library. Current peer integration boundaries:

| Repository | Mobile state | Connected scope |
|---|---|---|
| Reaper | Native-limited | Pure signed-int64 expression evaluation; not general `.rpr` execution |
| Pytyliki | Native-limited | Read-only CPU topology and memory snapshot; no benchmark or temperature sampler |
| Kaskad | Native-limited | Canonical K3 signed-int64 integer evaluation; not arbitrary precision |
| VentuSample | Native-limited | Bounded deterministic offline PCM generation and waveform metadata; no realtime DAW |
| OPlague | Adapter required | Typed native summary contract exists; Android importer and schema/digest validation are not connected |
| MEMENTO | Native-limited | RIFT C11 record lifecycle, CRC32 Capsule persistence, search and due projection; no Android notification delivery or sync |
| SAM | Catalogue only | Read-only queue-plan review mapped; no GitHub writes or merge action |
| Ynifed | Catalogue only | Read-only archive reader mapped; no federation writes or general `.ynq` execution |
| Kungen | Catalogue only | Curriculum reader mapped; offline content and bookmarks are not connected |

The native app reads display, battery, thermal and reduced-motion context where available. Unknown values remain unknown. The Continuum store is process-local, not kernel IPC.

## MEMENTO local-first workspace

ANTHEM vendors the upstream RIFT C11 library under Apache-2.0 with a pinned source commit and adjacent license/NOTICE. The Android JNI adapter uses strict UTF-8 conversion, bounded typed records, copy-validate-save-publish mutations and the upstream versioned Capsule file format in Android private app storage. It supports task/memo/alert records, archive/restore/crystallize lifecycle, search and explicit-time due projections. It does not schedule OS notifications, poll in the background, sync to cloud or claim complete RIFT reference-runtime parity.

## Internal DAK projects

Potreby is tracked through [open PR #659](https://github.com/Ivan-VHS/DAK/pull/659); the current X11/C++20 host is not an Android port. Entropy Relay is a separate C#/.NET 9 console game. Both are discoverable in ANTHEM with an explicit **Android port required** state; neither is presented as runnable on the phone. Klipot and DAK ID are also catalogued as host services that still need a mobile-native trust boundary.

## Unified catalogue

`mora/apps.json` remains the canonical first-party registry. `mobile-dak/contracts/repository-adapters.v1.json` records adapter status and capability boundaries for all nine peer repositories. The generated JSON is bundled in PWA and Android assets.

```sh
npm run catalog:verify
npm run catalog:sync
npm test
```

Cataloguing is not the same as implementing. Cockos and Olaab remain discoverable legacy identities; audio/DSP execution belongs exclusively to VentuSample.

## Native build

Current toolchain: JDK 17, Android Gradle Plugin 8.7.3, Gradle 8.9, Kotlin 2.0.21, Android SDK 35, NDK 27.2.12479018 and CMake 3.22.1.

```sh
gradle -p mobile-dak/android :app:testDebugUnitTest
gradle -p mobile-dak/android :app:assembleDebug
cmake -S mobile-dak/native -B build/dak-continuum -DDAK_CONTINUUM_BUILD_TESTS=ON
cmake --build build/dak-continuum --parallel
ctest --test-dir build/dak-continuum --output-on-failure
```

A checked-in Gradle wrapper and dependency-verification/lockfiles are still required for a hermetic offline build. The debug APK is not a production-signed release.

## Security and platform boundary

- No arbitrary shell, process execution or imported executable launch from the mobile UI.
- The current shell does not request location, microphone, network or device-admin permission.
- Native actions require versioned contracts, explicit grants, bounds, session epoch/revocation and audit evidence.
- Cross-repository connections use public APIs and explicit adapters, not private implementation imports.
- DAK's experimental x86_64 Stage 1 kernel is not an Android kernel or mobile OS session.
- An Android ROM/firmware track is separate: target device, kernel/HAL/boot chain, verified boot, recovery, OTA and physical-device qualification are required.

See [ROADMAP.md](ROADMAP.md), [mobile architecture](docs/DAK_ANTHEM_MOBILE_ARCHITECTURE_V1.md), [native continuum](docs/DAK_ANTHEM_NATIVE_CONTINUUM_V1.md), [threat model](docs/DAK_ANTHEM_THREAT_MODEL_V1.md) and [release gates](docs/DAK_ANTHEM_RELEASE_GATES.md).

`mora/apps.json` remains the canonical first-party registry. `mobile-dak/contracts/repository-adapters.v1.json` records adapter status and capability boundaries for all nine peer repositories. The generated JSON is bundled in PWA and Android assets.

## Lanthem — DAK Anthem mobile shell

The ANTHEM PWA now opens into the Lanthem-branded welcome screen and provides the matching black/white/signal-yellow home screen, app library, Settings and About pages. Its responsive UI uses the canonical Lanthem tokens: black surfaces, white typography, signal-yellow actions, neutral borders and adaptive mobile/tablet layouts.

The welcome screen is an **in-app PWA entry screen**, not an Android system lock screen. The PWA is not a mobile ROM, firmware, kernel session or privileged device manager. It deliberately shows device, network, storage and kernel values as unavailable until their real native providers are connected. The existing catalogue and Android companion adapters remain intact.

- `DAK-Stage1-x86_64.iso`: experimental x86_64 PC boot image.
- `DAK-ANTHEM-pwa.zip`: the PWA bundle with its shared static CSS dependencies. Extract it to a web host, serve over HTTPS, then open `/mobile-dak/` and use the browser's Add to Home Screen action.
- `DAK-ANTHEM-android-debug-universal.apk`: debug-signed preview for Android API 26+ on arm64-v8a or x86_64.

Preview assets are not production OS installers or universal firmware. Reaper's `dak-deploy` command discovers the exact allowlisted assets and verifies the GitHub-published SHA-256 digest before saving them. It does not execute, flash or install them.
