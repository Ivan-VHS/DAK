# NervaFind integration profile — VentuSample

**Profile version:** 1  
**Integration state:** repository-side search guidance; no runtime adapter  
**Product boundary:** NervaFind is a file/content discovery tool, not an audio browser, media player, waveform analyzer or plugin host.

## Purpose

Make VentuSample's source, presets, session descriptions, audio-evidence records and documentation easier to locate. The authoritative audio and session semantics remain in VentuSample.

## Recommended index scope

- `src/` — C++20 application, audio, preset, session and evidence code.
- `docs/` — architecture, supported formats, signal and session contracts.
- `tests/` — regression tests and deterministic fixtures.
- `schemas/`, `vocabulary/` and `data/` — selected versioned metadata and reference data.
- `assets/` and user-selected sample/pack directories — filename, path and available file-property search; add content extraction only for explicitly supported text sidecars and manifests.

The initial NervaFind format set can index source code, JSON, Markdown, CSV/TSV and logs. WAV/PCM audio is not an initial full-text format. Do not claim waveform search, audio transcription, similarity search or audio decoding as part of this integration.

## Useful queries

```text
name:creative_session
ext:cpp content:"canonicalJson"
ext:json content:"sampleRate"
ext:json content:"sourceSha256"
path:"docs" content:"offline renderer"
```

## Safety and correctness

- NervaFind must not render audio, load external plugins, invoke DSP, open audio devices or modify source assets.
- Session metadata may include source asset identifiers, hashes and licensing identifiers. Keep the selected index local and do not treat it as a license or rights decision.
- Do not index large media payloads for text extraction. Use file names and properties only where the operating system exposes them within the configured limits.
- Exclude build outputs, generated renders, caches and temporary audio files by default; select a render directory only when searching those outputs is intentional.
- A metadata match is not evidence that an audio file's content is identical to the indexed version. Refresh stale entries before use.

## Dependency rule

VentuSample has no runtime dependency on NervaFind. Its existing canonical JSON evidence and creative-session representations remain owned by VentuSample; NervaFind only locates the files that contain them.
