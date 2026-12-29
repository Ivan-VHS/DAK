# Repository OS adapter v1 — VentuSample content artifacts

**Role:** deterministic offline audio-content artifact producer.  
**Contract family:** ivan-vhs.repository-os.v1.  
**Status:** specified adapter; the existing pack formats remain authoritative for their own product payloads.

VentuSample exports content packages, not operating-system packages. The Repository OS adapter wraps existing ventusample.pack.v1 and ventusample.pack.v2 manifests without changing their schemas or making their fields appear to be OS dependencies.

## Mapping

- A generated or curated sound pack maps to a logical Package in the audio-content domain.
- A concrete manifest revision maps to PackageVersion, preserving the original pack schema version.
- Each WAV file maps to an Artifact with observed byte size and SHA-256 computed by the adapter from the emitted file.
- The original pack manifest is itself an Artifact and receives its own byte digest.
- Generator identity, version, seed, parameters and relevant algorithm version are provenance when actually available.
- Source audio is a provenance reference, not proof of ownership or redistribution rights.

The adapter must not add digest or signature claims into the v1/v2 payload itself unless those formats receive a separately versioned change. Keep the Repository OS wrapper distinct.

## Reproducibility and rights

A seed alone does not prove reproducibility. A reproducibility claim requires a pinned generator/build identity, deterministic algorithm/version, complete relevant parameters and stable output checksums. If any of these are missing, record not_assessed rather than pass.

The current pack formats may record a source filename but intentionally omit the full local path. Do not export local paths, user directories or sensitive workstation details. SHA-256 identifies bytes; it does not establish copyright ownership, license, consent or distribution permission. Rights evidence is unknown unless supplied and independently checked under a documented process.

## Safety and execution boundary

Rendering remains offline and explicit. The adapter does not upload audio, run a network service, install plugins, invoke a real-time audio engine, modify source samples or publish to a remote Package Repository. It may hash already-produced output files and write an explicitly requested local Repository OS manifest.

Audio content packs do not become DAK boot dependencies, application package dependencies or driver packages merely because they are represented in the common ontology.

## Verification gates

- Validate the wrapped original pack manifest against the exact v1/v2 schema selected by its schema field.
- Reject missing, symlinked, path-traversing, duplicate or unexpectedly large asset paths.
- Recompute asset and manifest byte sizes/digests using bounded streaming.
- Test stable output manifests for repeated deterministic renders with identical pinned inputs.
- Test that non-deterministic/unpinned inputs remain not_assessed.
- Ensure paths and rights assertions are not fabricated or leaked.
- Preserve existing offline DSP tests and golden audio fixtures.

No OS package solver integration, package signing, remote publication or real-time audio service is claimed.
