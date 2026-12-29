# OPlague migration to Reaper and Pytyliki

**Status:** migration specification; the current Python/Rust implementation remains in place pending parity evidence.

## Target ownership

- **Pytyliki:** bounded archive/INF/UDRV metadata parsing, normalized hardware identifiers, deterministic hashes and metrics, read-only Windows device inventory, and the narrow native diagnostics/telemetry primitives.
- **Reaper:** workbench workflows, UI, project/profile management, evidence graphs, report composition, policy decisions, localization and integration with the rest of the ecosystem.
- **Interop:** versioned typed Reaper↔Pytyliki records with explicit ownership and bounded buffers. Keep all imported files untrusted.

## Existing languages and boundaries

The current project contract declares Python 3.10+, JSON Schema and a partial Rust 2021 diagnostics ABI consumer. The README also documents a fixed read-only PowerShell query for Windows Plug-and-Play discovery. These are migration inputs; no claim is made that the conversion is already implemented.

## Vertical migration order

1. Move deterministic data contracts, schemas and diagnostics into Reaper modules.
2. Implement bounded parsing and normalization primitives in Pytyliki with exact limits for archive entries, decompressed size, paths, lengths, integer conversions and hashes.
3. Replace the fixed PowerShell PnP query with a Pytyliki read-only Windows API adapter, covered by fixtures and a Windows-only integration gate.
4. Move report generation, evidence lineage, candidate graph construction and user workflows into Reaper.
5. Replace the Rust diagnostics consumer with the versioned Pytyliki ABI and Reaper-side conformance tests.
6. Replace Python tooling and test runners; remove the old implementations only after parity and clean no-legacy builds succeed.

## Security invariants

- No driver installation, removal, enable/disable, unload, firmware write, package execution or archive payload extraction.
- Exact hardware-ID matches remain candidate edges only; they do not rank or certify driver safety.
- Untrusted input limits and digest semantics remain explicit. A checksum is not a signature.
- Unknown telemetry remains unknown; no fabricated devices, sensors or compatibility verdicts.
- Native calls are opt-in, path-explicit and capability-gated.

## Completion gate

Update project contracts, schemas, SBOM and workflows so executable application, collector, diagnostics and test logic are exclusively Reaper/Pytyliki. JSON Schema files remain declarative data contracts. The Python, Rust and executable PowerShell paths are removed only after all parity, negative, Windows and reproducibility gates pass.
