# VentuSample Creative Session v1

**Status:** native C++20 session model and canonical serializer implemented; generator/UI persistence integration is not yet connected.

## Purpose

Creative Session records the intent behind an offline render: session identity, seed, preset identity/version, timing and format parameters, imported source digests/licence labels, and ordered user-visible operations. It complements pack manifests: the session records how a job was configured; the existing manifest records exported artifacts and measured output evidence.

## Contract

- Schema: `ventusample.creative-session.v1`.
- Deterministic canonical JSON with stable field and array order.
- At most 64 source references and 2048 ordered events.
- Source references contain asset ID, SHA-256 and a licence identifier; the session does not copy or retain audio bytes or source paths.
- Event sequence numbers are contiguous and assigned by the ledger.
- BPM 60..190, bars 1..16, variations 1..32, swing 50..68%, and sample rates 22050/44100/48000/96000 Hz.
- Event identifiers are bounded ASCII tokens; values are bounded printable ASCII.
- Duplicate source IDs, malformed digests, invalid timing, control characters and capacity overflows are rejected.
- The module performs no file I/O, audio-device access, network activity or render execution.

## API

`ventu::session::validate`, `registerSource`, `appendEvent` and `canonicalJson` are declared in `src/creative_session.hpp`. The implementation is linked into `ventusample_core`.

## Current boundary

The model and serializer are implemented and independently tested. The Qt session browser, automatic capture from the generator, autosave/recovery and session-to-pack cross-reference remain future integration work. A session record does not prove that a render completed; exported WAV metrics and pack manifests remain authoritative for output evidence.

## Verification

`ventusample-creative-session` tests schema identity, deterministic serialization, source digest/licence retention, duplicate rejection, timing limits and event validation.
