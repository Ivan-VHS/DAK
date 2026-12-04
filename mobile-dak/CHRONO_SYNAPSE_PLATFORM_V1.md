# DAK CHRONO-SYNAPSE platform integration v1

**Contract:** dak.chrono-synapse.motion-snapshot.v1  
**Status:** Android foreground motion-capture slice implemented; desktop and cross-device integration remain pending.

## Android implementation

The Android companion contains ChronoSynapseSensorSession and a CHRONO-SYNAPSE module in DAK ANTHEM.

- Starting the module is an explicit user action.
- The collector registers the accelerometer and gyroscope on a dedicated HandlerThread with a requested 4,167 microsecond sampling period (approximately 240 Hz).
- Only acceleration magnitude, angular-velocity magnitude and monotonic sensor timestamps are retained. Magnitudes are normalized to bounded unsigned Q15 values.
- A fixed 128-slot ring uses primitive arrays. App code does not allocate collections or data objects inside its sensor callback; Android itself owns SensorEvent delivery and its allocation behavior.
- Nothing is written to disk or sent over a network. No typed text, key codes, touch content, coordinates, location, microphone or screen data are collected.
- Stop, Activity backgrounding and destruction unregister listeners, stop the HandlerThread and clear the in-memory ring.
- The Android manifest declares HIGH_SAMPLING_RATE_SENSORS for the requested sample rate. The module still remains off until the user starts it.

The current UI exposes sample counts and the latest bounded magnitudes for a local diagnostic preview. It does not yet stream snapshots into the Pytyliki transform core or render the dependency graph.

## Capability boundary

The Android collector does not request location, microphone, contacts, accessibility-service or network permissions. It does not capture global keyboard/touch streams. App-specific touch and scroll timing would need a separate first-party UI adapter with the same explicit consent and content-free contract.

## Desktop boundary

No desktop global keyboard/cursor hooks are introduced. The desktop target requires an app-scoped event adapter, visible consent control and a metadata-only contract. It must never capture typed content or raw pointer paths.

## Paired device boundary

The existing mobile session contract is not a peer-authentication protocol. No UDP multicast or unauthenticated socket is opened by this feature. Cross-device synchronization remains disabled until a locally paired, mutually authenticated, encrypted QUIC transport provides sequence validation, replay defense, capability scoping and peer revocation.

## Maturity

| Slice | Status |
|---|---|
| Android accelerometer + gyroscope registration | Implemented in source; device verification pending |
| Fixed-capacity in-memory motion ring | Implemented in source |
| Explicit start/stop and foreground cleanup | Implemented in source |
| Q15 feature normalization tests | Added; test execution pending |
| Pytyliki graph processing integration | Not implemented |
| Touch and scroll cadence | Not implemented |
| Desktop app-scoped capture | Not implemented |
| QUIC peer bridge | Not implemented |
| Graph rendering, haptics and live audio | Not implemented |
| Signed production APK | Not available |

## Verification

From the repository root:

- gradle -p mobile-dak/android :app:testDebugUnitTest
- gradle -p mobile-dak/android :app:assembleDebug

These commands are documented project commands. No build result is claimed until they are run in CI or on a provisioned Android toolchain.
