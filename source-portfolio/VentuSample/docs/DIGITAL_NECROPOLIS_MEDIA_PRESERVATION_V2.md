# Digital Necropolis — VentuSample Memory Media Profile v2.0

**Status:** proposed offline media-preservation and presentation profile · **Date:** 2026-12-05  
**Authority:** Kaskad [Digital Necropolis v2](https://github.com/Ivan-VHS/Kaskad/blob/feat/life-continuity-observatory-v1/docs/DIGITAL_NECROPOLIS_POST_MORTEM_INTEGRATION_V2.md).

## Purpose

VentuSample may provide offline preservation, rendering and accessible presentation for audio artifacts in a Digital Necropolis archive: voice recordings, music, interviews, oral histories, soundscapes and authored audio works.

The renderer does not claim that a voice recording is consciousness, that a voice model is the original person, or that generated speech represents a new statement from the deceased.

## Ingest and provenance

Each source recording keeps its original bitstream when available. The preservation workflow records:
- source medium and digitization chain;
- sample rate, bit depth, channels, codec/container and duration;
- original/derivative relationship and content hash;
- creator/performer/recording rights and post-mortem directive reference;
- known edits, gaps, noise treatment and conversion history;
- transcription and speaker-label confidence, with human correction provenance.

Lossy conversions are derivatives and cannot replace the preservation master. Cassette/tape originals are retained or managed under a documented conservation policy; digitization does not authorize destruction.

## Offline media workflows

- bounded WAV/media inspection and technical metadata extraction;
- deterministic render of approved derivatives;
- non-destructive restoration previews with settings stored in manifests;
- transcript-timed indexes where the transcript is reviewed;
- accessible audio summaries from selected archive records;
- optional sonification of storage-health or timeline data, clearly marked as generated media.

A generated voice/persona must have an explicit directive, clear synthetic disclosure and a separate output manifest. It may not be used for undisclosed impersonation, financial/contractual authorization or fabricated autobiographical claims.

## Architecture fit

Reuse the current offline renderer, bounded buffers, evidence envelope and pack manifests. Keep archive ingestion and rights validation in DAK/Reaper. VentuSample should receive only a prepared, rights-cleared media package, and export derivative packs with source hashes, transformation steps, seed/settings and output hashes.

No live microphone capture, ambient listening, network polling, background recording or real-time avatar voice path is introduced by this profile.

## Verification plan

Test lossless round-trip behavior where claimed, metadata preservation, source/derivative separation, stable hashing, manifest validation, deterministic rendering and malformed media rejection. Listening evaluations assess intelligibility and restoration quality, not the authenticity of a deceased person's consciousness.
