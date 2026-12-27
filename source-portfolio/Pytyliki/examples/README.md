# Pytyliki native C11 examples

These examples exercise the public C interfaces directly. They are compiled as part of the normal CMake test build and executed by CTest on the same platforms as the core test suite.

> Review: 2026-12-02 · These are bounded C11 API examples, not a separate application or a physical hardware driver sample. The audio example analyzes an in-memory float buffer; it does not decode WAV/PCM files.

## Examples

| Source | API surface | Boundary |
|---|---|---|
| [01_processor_profile.c](01_processor_profile.c) | Read-only CPU/architecture and physical-memory snapshot | Inspects the host; does not change processor settings |
| [02_memory_arena.c](02_memory_arena.c) | Caller-owned arena, aligned allocation, marks, rewind and statistics | Uses a bounded stack buffer; does not own external memory |
| [03_metric_geometry.c](03_metric_geometry.c) | Dot product, norm, distance and orthogonality | Deterministic numerical inputs |
| [04_benchmark_stats.c](04_benchmark_stats.c) | Median, nearest-rank percentile and robust timing statistics | Analyzes supplied samples; does not start a benchmark |
| [05_audio_analysis.c](05_audio_analysis.c) | Versioned stereo float-buffer analysis | Uses an in-memory synthetic buffer; it is not a WAV/PCM file decoder |

## Build and run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The example targets are named `pytyliki-example-*`. Each executable checks its own expected invariants and prints a stable `PYTYLIKI_EXAMPLE_...:PASS` marker. A non-zero exit status indicates a failed precondition or result check.

The examples are intentionally offline and bounded. They do not install drivers, change firmware, write physical MMIO, alter CPU power/frequency/affinity, access the network or launch external tools.
