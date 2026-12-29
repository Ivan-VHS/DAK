# VentuSample Architecture Decision Records

ADRs record durable decisions about the offline render engine, DSP ownership, plugin lifecycle, local preview playback and file/pack boundaries.

## Decisions

- [ADR-0001 — Offline core and Qt presentation separation](0001-offline-core-and-qt-boundary.md)
- [ADR-0002 — Deterministic DSP and pack compatibility](0002-deterministic-dsp-and-pack-compatibility.md)
- [ADR-0003 — Domain-adapted six-circle architecture](0003-domain-adapted-six-circle-architecture.md) — accepted mapping of the supplied manifesto to VentuSample's offline audio/DSP domain.
- [ADR-0004 — User-authorized intent–pact architecture](0004-user-authorized-intent-pact-architecture.md) — proposed cognitive workflow, Pact policy, local-first and user-sovereignty boundaries.
- [ADR-0005 — Local Playback Deck](0005-local-playback-deck.md) — bounded Qt Multimedia file playback, M3U, device selection and PCM16 WAV waveform preview, separate from offline DSP.

A new record supersedes older decisions explicitly; accepted records are not silently rewritten.
- [ADR-0005 — Ventu multitrack DAW product evolution](0005-multitrack-daw-product-evolution.md) — accepted product scope expansion from offline sample generator to desktop DAW.
