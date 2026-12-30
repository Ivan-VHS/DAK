# VentuSample Reaper operations

`media_pipeline.rpr` validates media metadata, reports content-digest duplicates, prepares deterministic offline session plans and compares session revisions. It does not implement audio DSP, open devices, render buffers, or write WAV files.

VentuSample remains the sole owner of audio generation, routing, DSP, mixing and PCM output in the ecosystem. Reaper is the declarative planning and validation layer.

Run from the repository root:

```sh
python -m reaper --check reaper-ops/media_pipeline.rpr
python -m reaper reaper-ops/test_media_pipeline.rpr
```
