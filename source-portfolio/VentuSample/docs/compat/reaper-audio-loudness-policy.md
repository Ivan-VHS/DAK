# Reaper-compatible EBU R128 report contract

This is a Reaper-language compatibility adapter maintained by **VentuSample**, the owner of offline audio analysis and pack-level metadata. It validates the legacy `pytyliki.audio-loudness.v1` report envelope and produces an advisory gain estimate only.

The adapter never opens audio, edits samples, writes assets, or establishes true-peak safety. It is kept as an integration fixture for installations that still emit the former Pytyliki-shaped report. New analysis implementations and report schemas are owned by VentuSample.

Files:
- `audio_loudness.rpr`: bounded map validator and gain-preflight contract.
- `audio_loudness_policy.rpr`: positive and negative conformance cases.
- `schemas/compat/pytyliki.audio-loudness.v1.schema.json`: retained report schema.

Reaper owns the language runtime; VentuSample owns the audio-domain contract and its versioning. This directory is integration data, not a second DSP implementation.
