# Migrated C11 processing modules

VentuSample is the sole owner of the migrated audio-processing code. The portable C11 modules formerly maintained inside Pytyliki now live under `src/compat/pytyliki-dsp/` and are built as `ventusample_pytyliki_dsp`.

## Transferred source

| File | Responsibility |
|---|---|
| `dsp.c` / `dsp.h` | bounded PCM16 WAV import/export, tone generation, gain, low-pass, compression, saturation and measurements |
| `dsp_engine.c` / `dsp_engine.h` | scalar block processing, biquad and FIR filters, limiter and block statistics |
| `sound_truth.c` / `sound_truth.h` | twenty named duties implemented as bounded offline buffer operations, an ordered transactional pipeline and explicit output validation |

The original boundary and processing-engine tests moved with the implementation to `tests/compat/`. They are compiled and registered with CTest; they are not left as unbuilt reference copies.

## Build contract

The project now enables both C11 and C++20. The imported module is compiled as C11 and linked into `ventusample_core`; it remains a separately addressable static target for callers that want the original API. On Unix-like systems the target links the platform math library.

```sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The module remains offline and buffer-based. It does not add an audio-device host, real-time callback, plugin loader or network service. The Sound Truth v1 catalog and Reaper control contract are documented in [Sound Truth Duties v1](SOUND_TRUTH_DUTIES_V1.md).

Audio-only diagnostics formerly in Pytyliki are now exposed through `audio_errors.h` / `audio_errors.c`, with Ventu-owned identifiers `VNT-A0107`–`VNT-A0109`. Their documentation and C tests live under `docs/audio-errors/` and `tests/compat/test_audio_errors.c`; CTest runs them as `ventusample-audio-diagnostics`.

## Manifest audit

Pack-v1 validation and normalized metadata comparison are maintained in `tools/ventusample_pack_audit.py`. The JSON Schema is in `schemas/ventusample.pack.v1.schema.json`; test coverage is in `tests/test_ventusample_pack_audit.py`. The audit reads manifest JSON only and does not open or modify files listed by the manifest.

A standalone example is available at `examples/compare_packs.py`.

## Additional analysis and genre compatibility modules

The remaining C11 APIs formerly built by Pytyliki were consolidated into this repository under `src/compat/pytyliki-dsp/`:

- `audio_dsp.c/.h`: bounded read-only PCM analysis (peak, RMS, DC, mid/side, frequency-band estimates and stereo correlation).
- `audio_genre.c/.h`: explicit numeric-envelope comparison; it reports fit against supplied ranges and does not infer genre or provenance.
- `audio_loudness.c`: preserved v1 fixed-48-kHz EBU R128 compatibility API and JSON envelope. The primary VentuSample integrated-loudness path remains the C++20 implementation in `src/audio_loudness.cpp`.

The original Pytyliki C tests and the analysis example now build and run from VentuSample CTest. The `pytyliki_*` symbol and schema names are retained solely for v1 compatibility; ownership and future changes belong to VentuSample. MIT provenance is preserved in `THIRD_PARTY_LICENSES/Pytyliki-MIT.txt`.

The transferred v1 contracts and their source-level explanations are preserved under `docs/compat/`:

- `AUDIO_DSP_CORE_V1.md`
- `AUDIO_GENRE_FINGERPRINT_V1.md`
- `AUDIO_LOUDNESS_V1.md`
- `GENREFLOW_AUDIO_ANALYSIS_BOUNDARY_V1.md`

The original v1 loudness schema remains at `schemas/pytyliki.audio-loudness.v1.schema.json` so existing consumers can validate historical reports. The `pytyliki` token is a compatibility contract identifier, not a statement of current repository ownership.
