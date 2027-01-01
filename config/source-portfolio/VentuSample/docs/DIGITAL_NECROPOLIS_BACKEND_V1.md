# Digital Necropolis — VentuSample Provider v1

**Role:** Immutable creative-asset and deterministic-session archive adapter.  
**Status:** Domain contract documented; export and session persistence remain governed by existing VentuSample behavior.

## Purpose

VentuSample contributes reproducible offline audio artifacts: generated samples, rendered packs, source slices, preset definitions, processing histories and Creative Session records. The archive preserves the inputs and provenance needed to identify or reproduce a render.

The archive subject is a creative project or audio asset, not a person or a captured voice identity. No microphone capture, voice cloning, remote recording or live audio surveillance is part of this protocol.

## Existing implementation to reuse

- Creative Session v1 records the seed, preset/timing context, source hashes/licence IDs and ordered operations.
- Audio Evidence stores validated render evidence and canonical JSON.
- Versioned pack manifests preserve exported file metadata and render metrics.
- Preset Store owns preset persistence; it remains distinct from archive retention.
- The audio engine is an offline renderer, not a real-time DAW, VST/AU host or cloud service.

Do not duplicate the Creative Session model or create a second preset/pack manifest format.

## Provider contract

Provider ID: `ventusample.asset_store`  
Domain schema: `schemas/ventusample.digital-necropolis-domain.v1.schema.json`

The canonical archive envelope supplies stable ID, payload digest, repository revision, parent links, lifecycle and retention. The VentuSample profile records:
- creative session ID and schema version;
- generator revision, deterministic seed, preset identity and ordered operations;
- source asset hashes, licence identifiers and attribution references;
- sample rate, channel count, frame count and output format;
- render SHA-256 and available peak/LUFS evidence.

A deterministic replay claim is valid only when every relevant generator version, seed, parameter, source asset and processing operation is present. Otherwise record the render as preserved but not fully reproducible.

## Required backend behavior

1. **Archive source:** store a reference and digest for each imported source asset; preserve licence and attribution metadata.
2. **Archive session:** seal the Creative Session descriptor independently from the rendered audio bytes.
3. **Archive render:** store the output as an immutable generation with file digest and render metrics.
4. **Derive:** a new render receives a new archive ID and parent links to its source assets/session.
5. **Verify:** compare exact render bytes, not only audio metrics or metadata.
6. **Migrate:** move assets across hot/warm/cold/offline storage classes without transcoding or changing content identity.
7. **Restore:** restore a new copy, verify bytes and session metadata, then expose it to the user.

## Invariants

- Offline rendering remains the only required execution mode.
- The archive path does not access a microphone, audio input device or live audio stream.
- No background network upload or telemetry is introduced.
- Source hashes, creator/source attribution and licence IDs remain attached to every derivative.
- Render measurements do not replace the audio payload digest.
- Re-rendering under a changed generator revision creates a new artifact; it never overwrites the old render.
- The Qt UI remains a client of the core and does not enter DSP or storage leaf libraries.

## Integration boundary

Reaper owns archive lifecycle policy and derivative lineage. VentuSample owns creative-session semantics, sample-pack metadata, audio evidence and offline asset I/O. Pytyliki may supply bounded low-level checks, while DAK may supply optional capability-gated storage. Reaper's optional bridge remains opt-in and must not become a mandatory dependency of the audio core.

## NEXT-10 implementation horizon

| Stage | Deliverable and gate | Confidence | Status |
|---|---|---:|---|
| 1. Domain schema | Session, render and licence metadata validate strictly | High | In progress |
| 2. Session mapping | Creative Session v1 exports to a stable archive descriptor | Medium | Predicted |
| 3. Asset manifest bridge | Each pack file receives stable ID, length, SHA-256 and source links | High | Predicted |
| 4. Licence preservation | All derived assets retain source licence/attribution references | High | Predicted |
| 5. Deterministic replay check | Missing seed/source/revision blocks exact-replay classification | Medium | Predicted |
| 6. Immutable generations | Changed renders create new IDs and retain parent relationships | High | Predicted |
| 7. Cold-tier migration | Byte-preserving transfer has pre/post hash equality | Medium | Predicted |
| 8. Restore tests | Restored WAVs and session descriptors pass byte and schema checks | Medium | Predicted |
| 9. Optional DAK storage | External storage requires explicit user-selected provider and capability | Low | Predicted |
| 10. Federation conformance | Audio assets pass common envelope, provenance and retention fixtures | Low | Predicted |

### Known / inferred / unknown

- **Known:** offline render, Creative Session, audio evidence and versioned pack manifests already exist.
- **Inferred:** these records can be composed into one archive entry without modifying the DSP graph or generator.
- **Unknown:** the preferred asset-store implementation, encryption/key provider, cold-storage target and retention schedule.

## Non-goals

No real-time audio host, cloud renderer, automatic microphone capture, voice identity replication, live stream capture, sample licensing bypass or silent source replacement is introduced.
