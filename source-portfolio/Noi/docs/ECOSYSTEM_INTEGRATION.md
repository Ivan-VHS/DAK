# Noi ecosystem boundary — 1.5.2

| Project | Boundary | State |
|---|---|---|
| Reaper | CineCore playback and Motion & Frame Review contracts | Source contracts included; native Reaper execution remains gated by its compiler/runtime. |
| OPlague | Visual Lab and codec/filter evidence | Local FFmpeg fallback; separate OPlague process is not assumed installed. |
| Pytyliki | Studio Control and read-only host inventory | Local fallback until its external protocol is connected. |
| VentuSample | Audio-production owner: mastering, loudness, effects and stems | External owner only; no Noi audio-processing module is bundled. |
| DAK | Desktop lifecycle and packaging boundary | Native platform scripts included. |
| Kaskad | Deterministic color/numeric verification | Local precision helpers. |
| DIND | Optional AI/VFX provider contracts | No inference is advertised without an installed provider. |
| SAM | Release quality and provenance | Local release-gate contract. |

Noi does not copy, execute, mutate or publish sibling repositories. Playback audio (stream selection, output volume and A/V sync) remains in the player; it is not an audio-production feature.
