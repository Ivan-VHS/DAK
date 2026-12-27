# VentuSample — Getting Started

A first session guide for deterministic, offline audio generation.

## 1. What VentuSample does

VentuSample creates repeatable loops, chops, beats, and production assets from explicit seeds, style profiles, and bounded parameters. Its portable engine combines C11 DSP components with a C++20 core. A Qt 6 desktop workstation is available when the required Qt modules are installed.

The documented audio contract is **offline rendering**. Do not assume this repository is a real-time DAW engine, live-recording system, VST/AU host, cloud service, or hardware audio driver.

## 2. Requirements

- CMake 3.21 or newer.
- C11 and C++20 compilers.
- Git.
- Qt 6 Widgets for the optional desktop workstation.

## 3. Build the portable core

This path does not require Qt:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## 4. Build the Qt workstation

When Qt 6 Widgets is available:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

If Qt is not detected, the portable core can still be configured, but the desktop executable will not be produced.

## 5. Start a production session

Choose a seed, a style profile, and bounded parameters. Use one of the included starter profiles in `examples/hip-hop-presets/`, such as:

- `east-coast-pocket-93.json`
- `boom-bap-crate-88.json`
- `g-unit-knock-93.json`
- `golden-era-chop-90.json`

The presets are parameter recipes, not bundled recordings or third-party sample packs. Keep the seed and preset version with exported assets to reproduce a session.

The engine supports bounded PCM16 WAV input, four-slice chopping, semitone resampling, offline processing, analysis, and PCM16 WAV export with a pack manifest. Respect the documented input limits in the README.

## 6. Open the desktop app

Build with `VENTU_BUILD_DESKTOP=ON`, then launch the generated desktop target using your build system. For a packaged Windows build, see [GitHub Releases](https://github.com/Ivan-VHS/VentuSample/releases).

## 7. Read next

See [Architecture](docs/ARCHITECTURE.md), [Feature matrix](docs/FEATURES.md), [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md), [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md), and the [preset collection](examples/hip-hop-presets/README.md).

## First contribution checklist

Keep rendering deterministic where promised, bound input sizes and processing parameters, add repeatability tests, and do not claim real-time or plugin-host functionality without an implemented and verified path.
