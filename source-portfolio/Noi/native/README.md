# Noi Native Core — C++20

A dependency-light, compilable native core for the unified four-function fabric. It provides rational-rate SMPTE timecode, deterministic keyframe interpolation and RGB/luma histogram, waveform-envelope and vectorscope-density analysis. It deliberately does not claim to render a GPU surface or decode media; those remain with the FFplay/FFmpeg host adapter.

## Build and test

```bash
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native --output-on-failure
```

`NOI_WITH_QT6_WIDGETS` is an optional toolchain check and is OFF by default. Qt6 is not required to build or use the C++20 core. The shipping application shell in this archive remains Python/Tk; no unverified Qt6 executable is included.
