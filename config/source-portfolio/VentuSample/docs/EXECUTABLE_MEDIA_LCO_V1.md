# Executable media preservation and LCO sonification v1

**State:** Python offline tools, regression tests and CTest registrations are committed to the integration branch.

## Implemented

- `tools/ventu_preserve.py` — content-addressed preservation copies, bounded source files, SHA-256 manifests, path/symlink protections, atomic manifest output and fixity verification.
- `tools/lco_sonify.py` — deterministic mono PCM16 WAV sonification for explicitly supplied, non-identifying, ordered LCO time series. Invalid/stale observations are silent. Output includes source and audio hashes and labels the audio as a sonification, not a measurement.
- Source media is read only; generated audio and manifests are derivatives with explicit provenance and limitations.

## Usage

```sh
python -m tools.ventu_preserve create --source-root ./masters --archive-root ./archive --manifest ./archive/manifest.json take.wav notes.txt
python -m tools.ventu_preserve verify --archive-root ./archive --manifest ./archive/manifest.json
python -m tools.lco_sonify --input ./lco-series.json --output ./lco-series.wav --metadata ./lco-series.sonification.json
```

## Verification

```sh
python -m unittest tests.test_media_preservation tests.test_lco_sonify -v
```

or run the registered CTest cases after the normal CMake configure/build step.

## Boundaries

No microphone capture, live alarm engine, background polling, streaming upload, cloud transcription or autonomous medical interpretation is implemented. Sonification is a representation of selected numeric values, not the original physical signal and not scientific evidence on its own.
