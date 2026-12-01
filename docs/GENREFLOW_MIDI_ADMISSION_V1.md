# DuckOS GENREFLOW MIDI Admission Contract v1

**Genre/compiler authority:** Reaper / GENREFLOW  
**MIDI parser and offline processing:** VentuSample  
**OS admission adapter:** `duckos/audio/genreflow.rpr`  
**Verification:** Reaper reference engine and VM  
**Status:** executable user-space policy contract

## Purpose and boundary

GENREFLOW is a genre-oriented musical programming language. Reaper owns its
genre semantics, composition model, compiler and musical IR. VentuSample
parses Standard MIDI Files and owns offline DSP/rendering. Duck OS does not
reimplement either component. It validates a compact import descriptor
produced by a trusted, separately bounded MIDI parser.

The policy accepts only offline import. It is not a MIDI decoder, playback
engine, sequencer, kernel audio driver, scheduling implementation or
capability grant.

## Request record

The v1 request is an 11-field Reaper list:

`[format, ppq, bpm, meter_numerator, meter_denominator, track_count,
event_count, seed, offline_worker, audio_callback, external_upload]`

| Field | Accepted range |
|---|---|
| format | SMF0 or SMF1 |
| ppq | 24..9600 |
| bpm | 20..400 |
| meter numerator | 1..32 |
| meter denominator | 1, 2, 4, 8 or 16 |
| tracks | 1..256 |
| parsed events | 1..1,000,000 |
| seed | non-negative integer |
| offline_worker | true |
| audio_callback | false |
| external_upload | false |

The output is a stable decision string: `ADMIT_OFFLINE_IMPORT` or a
specific `REJECT_*` reason. The accepted count bounds must also be enforced
by the parser itself before this record is constructed; a policy over a
caller-supplied descriptor cannot prove the allocation or contents of the
underlying file.

## Explicitly denied effects

The contract rejects realtime/audio-callback execution and external upload.
It does not authorize filesystem writes, network access, device access, MMIO,
DMA, IRQ, driver loading or firmware operations. Device and kernel enforcement
remain separate native work with independent capabilities and test backends.

## Verification

The policy fixture is `duckos/audio/genreflow_tests.rpr`. It checks valid
format-1 import and malformed schema, format, PPQ, tempo, meter, event-count,
callback and upload rejection. The existing Reaper contract workflow executes
it with both the tree-walk reference engine and VM.

```sh
PYTHONPATH=projects/reaper python -m reaper --check duckos/audio/genreflow_tests.rpr
PYTHONPATH=projects/reaper python -m reaper duckos/audio/genreflow_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm duckos/audio/genreflow_tests.rpr
```
