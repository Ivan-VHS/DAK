# Ecosystem Foundation v1

Portable standard-library project and multimedia foundation. The local `foundation.json` profile defines repository ownership, subsystems, capabilities and verification commands.

- Multimedia: bounded format probing, packet timestamps, codec/backend registry, PCM WAV decode/encode, bounded resampling and playback transport.
- Cross-platform: host/architecture report and explicit capability checks; physical devices remain host-specific adapters.
- Project analyser: bounded language/build/test/CI/docs/media inventory and declared subsystem-path checks.
- Function map: stable subsystem IDs and repo-specific primary functions.
- Consolidator/unifier: domain grouping and reviewable proposals; never deletes or merges source files.
- Improver: preview-first JSON/text normalization; `--apply` creates backups. Native formatters are detected, never invoked implicitly.
- Event ledger: local-only, disabled by default; no network telemetry or source upload.

Run from the repository root:

```sh
python ecosystem-foundation/ecosystem_foundation.py --root . analyze
python ecosystem-foundation/ecosystem_foundation.py --root . consolidate
python ecosystem-foundation/ecosystem_foundation.py --root . capabilities
python ecosystem-foundation/ecosystem_foundation.py --root . improve
python -m unittest discover -s ecosystem-foundation/tests -v
```

**Media boundary:** PCM WAV is the only built-in codec path. Other codecs/containers, muxing, GPU processing and physical audio/video output require explicitly installed, conformance-tested host adapters. Header detection is not decoding; playback state is not audible output without a platform sink.
