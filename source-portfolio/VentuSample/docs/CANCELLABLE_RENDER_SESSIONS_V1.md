# Cancellable Render Sessions v1

**Status:** implemented on `feat/cancellable-render-progress-v1`.

VentuSample's offline pack generator now exposes a cooperative cancellation token and a progress callback. The Qt workstation uses both to present actual file-level progress and a Cancel action.

## User-visible behavior

- Progress counts successfully rendered and exported WAV assets against the number planned for the selected target.
- MIDI is completed within the corresponding WAV export step; progress is therefore counted by audio assets, not by the number of output files.
- Cancel requests are handled at safe output boundaries. A currently running render/export is allowed to finish before cancellation takes effect.
- On cancellation, only WAV and MIDI paths created by the current batch are removed. Existing files in the destination directory are not touched.
- The pack manifest is not published for a cancelled batch.
- The result reports cancellation separately from render errors and preserves the honest completed/total counters for logs and UI.
- Closing the application requests cancellation before joining the worker.

## Engine API

`ventu::generatePack` accepts optional parameters:

```cpp
const std::atomic_bool* cancelRequested = nullptr;
ventu::ProgressCallback progress = {};
```

The callback receives `(completedFiles, totalFiles)` after each successfully exported WAV asset. Existing call sites remain source-compatible because both arguments are optional.

`BatchResult` exposes `completedFiles`, `totalFiles` and `cancelled`. A cancelled result is not considered a successful completed pack.

## Verification

The generator regression suite now cancels both a multi-variation loop pack and an eight-part one-shot kit after the first WAV has been exported. It verifies:

- cancellation is reported distinctly from a render error;
- progress counts only completed audio assets;
- the planned total is stable for both ordinary and one-shot exports;
- partial WAV/MIDI outputs are removed;
- the manifest is not written;
- an unrelated sentinel file in the export folder survives unchanged.

Run the normal core or Qt build/test commands from the README:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## Deliberate limitation

Cancellation is cooperative between exported audio assets, not sample-by-sample inside the DSP renderer. This keeps the audio core deterministic and avoids adding unsafe interruption points to inner DSP loops. A long-running current WAV may finish before the Cancel request is applied.
