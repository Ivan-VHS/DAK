# Mobile Backend Foundation — Pytyliki

## Decision
Pytyliki remains a local-first native systems workstation. Mobile support is an optional companion/API surface, not a replacement for the C11 measurement core and not a claim that iOS/Android expose desktop processor, privileged, affinity, RAS or MMIO facilities.

## Target architecture
- **Core authority:** existing C11 contracts and bounded measurement engines.
- **Transport boundary:** versioned, typed API DTOs; JSON over loopback/local IPC for companion integration, HTTPS only for explicitly configured remote exchange.
- **Mobile client:** read-only device profile, supported metrics, measurement history, report viewing and user-initiated export.
- **Platform adapters:** Android/iOS capability discovery, each reporting `available / unavailable / permission_required / unsupported`; never fabricate absent values.
- **Privacy:** no telemetry upload, background polling or device fingerprint transmission by default. Reports are user-selected, redacted and consented.

## Implementation stages and gates
1. Inventory native ABI, CLI/report schemas, build targets and existing app entry points.
2. Define API versioning, capability negotiation, error model, request limits and provenance.
3. Implement a host-side service adapter over existing C11 APIs; no duplicate benchmark logic.
4. Add Android/iOS client integration only where platform SDK/build infrastructure exists.
5. Add contract tests, fuzz/bounds tests, transport security tests and schema compatibility checks.
6. Document supported platforms and explicit unsupported hardware operations.

## Release acceptance
No mobile claim until a real client, service lifecycle, API integration and device/platform tests exist. Simulation must be labelled. Preserve C11 ownership, deterministic tests and evidence-based metric semantics.
