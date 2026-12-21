# DAK ANTHEM Mobile Architecture v1

Product identity: DAK ANTHEM. Interface language: BLACKLINE.

## Boundary and layers
The Android app is a native companion shell, not a bootable mobile OS, Android fork, ROM, kernel or privileged device manager. The PWA is an installable web preview. Native service calls require a separately implemented host, authenticated capability grants and versioned responses. Browser mode must report native-host unavailable instead of fabricating telemetry.

Presentation -> Android host -> capability broker -> repository adapters -> DAK kernel/services. Adapter dependencies flow only through public versioned APIs. No peer repository imports another peer's private implementation.

## Contract
Contract ID dak-anthem.mobile.v1; schema at contracts/mobile-session.v1.schema.json. Request fields: contract, requestId, capability, args, optional sessionEpoch. Responses must carry boolean ok and requestId. Unknown/ungranted capabilities, malformed input, stale epochs and oversized data are rejected. No arbitrary shell, dynamic library loading, driver install, bootloader operation or silent hardware write.

## Adapters
Reaper pure signed-i64 evaluation; Pytyliki read-only CPU/memory measurements; OPlague typed read-only evidence publication (platform importer pending); VentuSample deterministic offline PCM; Kaskad canonical K3 signed-i64 evaluation; MEMENTO local RIFT/Capsule records. Ynifed and SAM remain canonical project references, while Kungen opens its published handbook. The adapter registry and ecosystem catalogue state exact scope and non-implemented features.

## Privacy and release gates
No telemetry upload by default. MEMENTO records are stored in the Android app-private Capsule file. PWA notes remain session-local. Data needs provider, timestamp, units and evidence status; unsupported is not zero. Native release requires pinned Gradle wrapper/dependencies, broker tests, emulator and physical device smoke, accessibility/offline tests, signed APK/AAB, checksum/SBOM/provenance and install/update/rollback/uninstall docs. Kernel/ROM claims require separate bootable target and hardware evidence.


## Native desktop-mobile vertical slice

The shared native state implementation, provider scope, build commands and explicit kernel/IPC limitations are documented in [DAK ANTHEM Native Continuum v1](DAK_ANTHEM_NATIVE_CONTINUUM_V1.md). Third-party source and license notices for the bounded K3 port and the vendored MEMENTO RIFT/Capsule implementation are in [native continuum notices](../native/THIRD_PARTY_NOTICES.md). The machine-readable adapter registry is `contracts/repository-adapters.v1.json`.
