# Modular Driver Fabric v1

OPlague owns evidence collection and deterministic package composition. DAK owns
the operating-system driver ABI, admission policy, resource arbitration and
runtime lifecycle. The boundary is a versioned manifest; OPlague never loads,
installs, extracts or executes driver payloads.

## Component model

A bundle is assembled from independently versioned components with roles:
`core`, `bus`, `device`, `protocol`, and `feature`. Every component declares
a SHA-256 digest, ABI, architecture, bus scope, trust state, provided and
required capabilities, provenance and evidence references.

The composer reuses an existing component only when its digest identity and
all target gates still match. A bus, architecture or ABI mismatch replaces
only the affected role. Unknown or unverified trust is not eligible. Missing
roles, capabilities and dependency cycles leave the result in
`review-required`; no fallback to a similarly named component is permitted.

## Compatibility gates

- Exact ABI match; `any` is allowed only for explicitly bus/architecture
  independent components.
- Exact target architecture or explicit `any`.
- Exact bus or explicit `any`.
- Verified trust state and valid SHA-256 metadata.
- Explicit capability dependencies with deterministic topological ordering.
- Device Hardware ID evidence remains a candidate signal, not certification.

## OPlague API

`tools.modular_driver_fabric.compose_bundle(components, target, required_roles,
current=())` returns a deterministic manifest with selected, retained,
replaced, added, rejected and unresolved components. It is metadata-only.

Run:
```sh
python -m unittest tests.test_modular_driver_fabric -v
```

## DAK integration contract

DAK consumes the generated manifest only after validating its schema version,
component digests, ABI, target architecture, bus, capabilities, signature
evidence and resource claims again. DAK is authoritative: OPlague output is
input evidence, not permission to map or start a driver. A changed component
must not invalidate unrelated components, but the complete bundle must pass
DAK admission before any future activation path.

## Current limits

This release adds the deterministic composer and DAK's host-testable native
admission primitive. It does not implement real PCI enumeration, payload
linking, signing, kernel mapping, interrupt/DMA setup, or live driver loading.
Those require platform-specific native backends and independent hardware
validation.
