# Mobile Backend Foundation — OPlague

## Decision
OPlague is a read-only device/driver evidence workbench. Mobile integration is for browsing, comparing and sharing evidence—not installing, loading, modifying or repairing drivers.

## Target architecture
- Existing inspection engine and versioned report formats remain authoritative.
- Service/API accepts bounded report artifacts and supported offline inspection inputs; validates size, type, archive/path limits and schema.
- Mobile client provides device/report inventory, hardware-ID candidate review, provenance and export.
- Live PnP/device access is platform-gated; mobile OS restrictions must return explicit unavailable states.
- Untrusted packages are never executed, installed or silently extracted; hashes are integrity identifiers, not publisher trust.

## Implementation stages and gates
1. Audit report schemas, UDRV/INF/PE parsers, resource limits and CLI entry points.
2. Define upload/download contracts, provenance, limits, errors and retention policy.
3. Reuse existing parsers through a narrow adapter; reject unsupported live-device requests.
4. Add mobile read-only report and candidate-review API.
5. Test malicious archives, traversal, decompression bombs, schema confusion, privacy and authorization.
6. Publish platform capability matrix.

## Release acceptance
No mobile compatibility certification or driver action. Exact hardware-ID matches remain review candidates. Every imported file is treated as hostile.
