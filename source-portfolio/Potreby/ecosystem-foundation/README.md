# Ecosystem Foundation v1

Portable standard-library project and multimedia foundation, specialized by `foundation.json`.

- Media base: bounded header probing, packet/timebase model, backend registry, PCM WAV decode/encode, bounded resampling and playback transport.
- Cross-platform host capability inventory; OS-specific devices require explicit host adapters.
- Bounded project analyser: language/build/test/CI/docs/media inventory and declared subsystem-path validation.
- Stable subsystem/function registry plus non-destructive consolidation and unification proposals.
- Safe improver: preview-first JSON/text normalization; explicit apply creates backups. No guessed native-code rewrites.
- Transparent event ledger: local-only, opt-in and disabled by default; no source upload or network telemetry.

Commands: `python ecosystem-foundation/ecosystem_foundation.py --root . analyze`, `consolidate`, `capabilities`, `improve`; tests: `python -m unittest discover -s ecosystem-foundation/tests -v`.

PCM WAV is the only built-in codec path. Other codecs/containers, muxing, GPU processing and physical media I/O require explicitly installed, conformance-tested adapters. Header probing is not decoding; playback state is not physical output.
