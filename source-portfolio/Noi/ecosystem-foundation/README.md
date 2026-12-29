# Ecosystem Foundation v1

Portable standard-library foundation specialized for the Noi playback client.

- Format probing and metadata inventory; PCM WAV decode/encode is built in.
- Bounded playback transport state and queue backpressure; physical output requires a real platform sink.
- Codec backend registry reports unavailable decoders honestly until installed and conformance-tested.
- Cross-platform host/architecture discovery and backend capability reporting.
- Bounded project analyser for languages, builds, tests, CI, docs, media assets and subsystem paths.
- Stable function/subsystem map, non-destructive consolidation and domain unification proposals.
- Preview-first JSON/text improver with backups on explicit apply.
- Local-only event ledger disabled by default; no source uploads or network telemetry.

Run `python ecosystem-foundation/ecosystem_foundation.py --root . analyze`, `consolidate`, `capabilities`, `media path/to/file.wav --decode-wav`, or `improve`. Test with `python -m unittest discover -s ecosystem-foundation/tests -v`.

PCM WAV is the only built-in codec. MP3/AAC/Opus/FLAC, H.264/HEVC/AV1/VP9, container demuxing/muxing, subtitle rendering and physical device output require real installed backends. A transport state machine is not a full FFmpeg/MPV replacement.
