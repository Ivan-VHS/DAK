# Repository OS adapter v1 — OPlague driver-package evidence

**Role:** read-only device, driver-package and signature evidence.  
**Contract family:** ivan-vhs.repository-os.v1.  
**Status:** specified adapter; current OPlague capabilities remain inspection-only.

OPlague contributes a domain-specific evidence adapter. It does not own the system package database, OS dependency solver, repository publisher or driver deployment path.

## Inputs and evidence

The adapter may normalize existing UDRV, INF, ZIP, PE and selected-file Authenticode inspection results into Repository OS evidence records.

For UDRV v1, preserve the producer's exact manifest identity, declared package ID/version, payload paths, sizes and SHA-256 digests. The existing inspector checks the exact declared payload inventory and bounded archive/path/resource constraints without extracting the archive. Do not silently reinterpret a UDRV container as a Debian or RPM package.

For each file, preserve:
- exact normalized relative path and declared/observed size;
- expected and observed digest, with mismatch represented as fail;
- source container digest and parser/inspector version;
- signature result and platform/backend limitations;
- capture timestamp, source identity and explicit evidence references.

A SHA-256 match proves byte identity relative to the manifest, not publisher identity. UDRV v1 does not itself establish a signed archive trust chain. Authenticode inspection is a separate Windows-only operation for selected files; a Windows Valid result is not a driver safety or device-compatibility certification.

## Device compatibility boundary

The current compatibility graph creates candidate edges only for exact normalized hardware-ID matches. A candidate is not a compatibility verdict, rank, trust decision or permission to install. Architecture, OS build, catalog signature, revocation, service directives, package provenance and rollback must be checked by separate policy gates.

## Side-effect invariants

The adapter never installs, stages, loads, enables, disables, removes, extracts, repairs or rolls back a driver. It does not modify the registry, device configuration, firmware or repository. Exporting a report is an explicit local output operation. Every emitted record states install_attempted=false and system_modified=false.

## Repository OS mapping

- UDRV package identity maps to Package/PackageVersion only through an explicit adapter mapping.
- The UDRV manifest and inspected payload files map to Artifact records with exact digest/size.
- Authenticode and catalog checks map to Signature/Evidence only when an actual verifier result and signer details are available.
- Exact hardware-ID edges map to candidate compatibility evidence, never depends_on or provides relations.
- OPlague does not publish RepositoryIndex or Snapshot records for system repositories.

## Verification gates

Add tests for malformed manifests, duplicate/case-colliding paths, traversal, undeclared/missing entries, size/hash mismatch, resource-limit violations, invalid or unavailable signatures, unknown OS/architecture evidence and exact-match versus near-match IDs. Preserve platform-specific unavailable states rather than fabricating results.

No installation, loading, extraction, network publishing or rollback execution is part of this adapter.
