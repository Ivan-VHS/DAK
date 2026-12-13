# NEXT-10 — DAK CHRONO-SYNAPSE platform

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect Android host and session contracts | Existing activity, JNI, manifest and test commands reviewed | None identified | High | Verified |
| 2 | Define Android sensor scope | Explicit start, foreground-only and content-free metadata | High-rate permission required | High | Verified |
| 3 | Implement motion collector | Primitive bounded ring, sensor unregister and clear on stop | Sensor availability differs by device | Medium | Added, unverified |
| 4 | Add feature tests | Q15 normalization and invalid numeric input cases | Android local test runtime | High | Added, unverified |
| 5 | Verify target package | Gradle unit tests and debug assemble | No local Android SDK evidence available here | Medium | Planned |
| 6 | Connect transform bridge | Versioned ABI and bounded snapshot handoff | Existing mobile native ABI must remain compatible | Low | Planned |
| 7 | Add app-scoped gesture intervals | Compose/touch adapter with no content or raw coordinate retention | Gesture source and UI lifecycle | Low | Planned |
| 8 | Implement initial desktop adapter | Qt application-scoped key/wheel/click intervals, explicit checkbox, bounded primitive ring and C++ tests | Qt event-loop coverage and native platform verification | Medium | Added, unverified |
| 9 | Implement paired local bridge | QUIC authentication, replay protection and revocation | Key lifecycle/security review | Low | Planned |
| 10 | Integrate graph and release | Native graph, haptics/audio gates, signing and checksums | No release artifacts until acceptance | Low | Planned |

## Known / Inferred / Unknown

- Known: DAK Android host includes an opt-in foreground accelerometer/gyroscope collector with a bounded in-memory ring. The Qt desktop host includes opt-in event-type timing for key press, wheel and mouse-button press, without reading event payloads.
- Inferred: a bounded foreground sensor ring is a low-risk first platform slice before native graph integration.
- Unknown: real Android device sampling rate and power behavior, Qt desktop CI/device verification, DAK-to-Pytyliki C17 ABI integration, end-to-end latency, QUIC pairing and signed release evidence.
