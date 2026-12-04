# DAK ANTHEM Mobile Architecture v1

Product identity: DAK ANTHEM. Interface language: BLACKLINE.

## Boundary and layers
The Android app is a native companion shell, not a bootable mobile OS, Android fork, ROM, kernel or privileged device manager. The PWA is an installable web preview. Native service calls require a separately implemented host, authenticated capability grants and versioned responses. Browser mode must report native-host unavailable instead of fabricating telemetry.

Presentation -> Android host -> capability broker -> repository adapters -> DAK kernel/services. Adapter dependencies flow only through public versioned APIs. No peer repository imports another peer's private implementation.

## Contract
Contract ID dak-anthem.mobile.v1; schema at contracts/mobile-session.v1.schema.json. Request fields: contract, requestId, capability, args, optional sessionEpoch. Responses must carry boolean ok and requestId. Unknown/ungranted capabilities, malformed input, stale epochs and oversized data are rejected. No arbitrary shell, dynamic library loading, driver install, bootloader operation or silent hardware write.

## Adapters
Reaper policy results; Pytyliki read-only measurements; OPlague bounded evidence inspection; VentuSample offline asset render; Kaskad deterministic expression evaluation. Capability declarations do not imply that a live adapter is implemented.

## Privacy and release gates
No telemetry upload by default. Local notes remain session-only until explicit export. Data needs provider, timestamp, units and evidence status; unsupported is not zero. Native release requires pinned Gradle wrapper/dependencies, broker tests, emulator and physical device smoke, accessibility/offline tests, signed APK/AAB, checksum/SBOM/provenance and install/update/rollback/uninstall docs. Kernel/ROM claims require separate bootable target and hardware evidence.
