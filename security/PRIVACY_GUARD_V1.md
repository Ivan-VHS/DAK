# Privacy Guard C11 — v1

## Purpose

privacy_guard is a host-testable, C11 privacy-audit library owned by DAK. It helps the device owner review security metadata and respond to suspected stalkerware or unauthorized sensor access.

The library is deliberately a defensive audit component, not a surveillance agent.

## Security boundary

All audit functions accept bounded, caller-owned metadata snapshots. The library itself does not:

- enumerate another person's processes or installed applications;
- read files, messages, credentials, browser history or private content;
- probe a network, contact a remote service or upload reports;
- activate, record from or silently access a camera or microphone;
- collect or transmit location;
- install persistence, hide itself, evade detection or run covertly.

A platform adapter may collect metadata only from the local device under the device owner's visible privacy/security workflow. The library does not implement platform enumeration adapters.

## C11 API

| Function | Responsibility |
|---|---|
| dak_spyware_process_audit | Review supplied process metadata for hidden, unapproved, privileged or remote-control indicators |
| dak_hidden_app_detector | Flag hidden user-installed applications lacking recorded approval |
| dak_permission_auditor | Review sensitive permission grants and visible-use indicators |
| dak_startup_persistence_scan | Review supplied startup entries for hidden, unsigned or untrusted configuration |
| dak_network_connection_audit | Compare supplied connection metadata with an approved endpoint policy |
| dak_camera_access_monitor | Flag active camera access without consent and a visible indicator |
| dak_microphone_access_monitor | Flag active microphone access without consent and a visible indicator |
| dak_location_access_audit | Flag active location access without recorded consent |
| dak_credential_exposure_check | Evaluate exposure metadata; never reads credential contents |
| dak_unauthorized_access_alert | Append generic findings to DAK's bounded event journal |
| dak_tracking_device_detector | Surface repeated OS-provided unknown-tracker alerts |
| dak_evidence_integrity_guard | Verify a canonical evidence-record hash chain through a caller-supplied SHA-256 implementation |
| dak_emergency_privacy_lock | Request an owner-confirmed, interactive, visibly indicated camera/microphone/location privacy control |

## API semantics

- Input snapshots are read-only and bounded by DAK_PRIVACY_MAX_OBSERVATIONS.
- Reports are caller-owned and fixed-capacity. Excess findings are counted in dropped_count.
- A finding is a review signal, not proof of compromise or malicious intent.
- Unknown state must remain unknown; the adapter must not convert missing telemetry into a clean result.
- The evidence guard requires a SHA-256 callback. The caller is responsible for supplying a correct, reviewed implementation; the library does not claim to provide cryptography itself.
- The emergency lock never runs automatically. The adapter is called only when owner confirmation, interactive confirmation and visible feedback are all true. The adapter must enforce only the explicitly requested local resource mask.
- The module does not grant remote users or relationship partners access to a device or its data.

## Build and tests

The library is built as dak_privacy_guard with C11 and links to the existing dak_event_journal target. Contract tests are registered as dak-privacy-guard-contracts.

Configure/build/test using the normal DAK CMake workflow:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_privacy_guard_tests
ctest --test-dir build -R dak-privacy-guard-contracts --output-on-failure
~~~

These commands are validation instructions; results must be reported only after they have actually run on a target environment.
