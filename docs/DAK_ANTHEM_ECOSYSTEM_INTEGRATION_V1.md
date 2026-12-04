# DAK ANTHEM Ecosystem Integration v1

DAK ANTHEM is the mobile product identity; BLACKLINE is its UI visual system. DAK remains the owner of the mobile shell, trust boundary and cross-repository adapter contracts.

## Repository map

| Repository | Mobile service | Authority and limits |
|---|---|---|
| Reaper | policy/effect decisions | Reaper Semantic Core; reference-runtime evidence required |
| Pytyliki | processor snapshot and bounded measurements | read-only public core/ABI; preserve measurement provenance |
| OPlague | read-only device/package evidence summary | typed C ABI accepts a schema-validated oplage.device-snapshot.v1 summary and preserves its digest/provenance; no driver install or load |
| VentuSample | deterministic offline asset render | offline renderer; no mic/background capture |
| Kaskad | canonical expression and atlas evaluation | versioned math/evidence API; no theorem status inflation |
| DAK | session, capability broker, UI and native package | owns user consent, authorization, session epoch, revocation and release |

## Integration sequence
1. Freeze request/response schema and threat model.
2. Audit each peer's public headers/exports and exact source build target.
3. Implement one adapter at a time against existing APIs; no duplicate core logic.
4. Add peer-local unit tests and DAK host integration tests.
5. Run schema compatibility tests and Android emulator smoke.
6. Sign/package only after reproducible build and release provenance are established.

The six repositories currently have contract/scaffold commits on a shared feature branch name. That does not mean native services are connected. Adapter status is recorded per manifest and must advance only with tests and verified API bindings.
