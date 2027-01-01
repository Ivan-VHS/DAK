# Foundation contract v1

- Noi owns playback UX and client integration, not system drivers or the canonical audio DSP engine.
- Duck owns OS media services and device sinks; VentuSample owns audio/DSP; DIND owns production orchestration.
- PCM WAV is the built-in codec path. Unsupported decoders/demuxers must report unavailable.
- Project scans are bounded, read-only and skip symlinks.
- Consolidation creates review proposals only; no automatic file deletion or merging.
- Improvements are preview-first; explicit apply creates backups.
- Event logging is local-only and disabled by default; no source-content capture or network export.
- Device sinks, decoder backends and subtitle renderers require actual implementations and conformance tests before being advertised as available.
