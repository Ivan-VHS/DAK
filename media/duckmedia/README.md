# DuckMedia — codec and playback runtime

DuckMedia is a native, headless multimedia subsystem. It is **not a media-player application**: it provides container I/O, codec entry points, frame conversion, audio primitives, playback state/timing, and output-sink APIs for operating systems and production applications.

The canonical implementation is owned by Duck (the DAK repository). Reaper provides a language-facing contract/FFI boundary; DIND consumes the engine from its permissioned media host. The same source package can be built independently.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

No FFmpeg, libmpv, SDL, GPU SDK, or third-party codec dependency is used by the built-in path.

## Current native baseline (v0.1.0)

| Layer | Implemented | Notes |
|---|---|---|
| Demux | RIFF/WAVE; YUV4MPEG2 | Bounded parsing, chunked reads, seek for both baseline formats |
| Audio decode | U8, S16LE, S24LE, S32LE, F32LE PCM | Converts to interleaved float32 |
| Audio encode/mux | PCM S16LE WAV | Streaming writer with final RIFF header patch |
| Video decode | Raw YUV420P from Y4M | Software decode/copy path |
| Video conversion | YUV420P to RGBA8 | BT.601 limited-range conversion |
| Audio processing | Gain, linear resampling, bounded SPSC ring | Host can connect the ring to its audio callback |
| Playback runtime | Start, pause/resume, seek, EOF/failure states, timestamps, external/audio/video master clock, rate and frame scheduling | Headless sink callbacks; no player UI |
| Codec extension | Versioned codec registry ABI | External codec modules can register decoders |

## Deliberate boundary

This is a tested native foundation, **not yet feature-parity with FFmpeg + mpv**. The baseline does not claim H.264/HEVC/AV1/VP9, AAC/MP3/Opus, MP4/MOV/MKV/AVI, subtitles, network protocols, hardware decode, HDR/10-bit, or production-grade multi-stream A/V container interleaving. Those require independently implemented codec/container modules, conformance suites, and platform evidence. The registry and packet/frame ABI are the extension seam; unsupported inputs fail closed.

No hidden delegation to FFmpeg or libmpv occurs. The design also avoids pretending that a generic callback is already a working Duck hardware driver: device adapters must implement the documented host/OS sink contract.

## Integration ownership

- `integrations/duck/`: Duck system media service and audio/video sink boundary.
- `integrations/reaper/`: Reaper import/FFI contract only; Reaper itself does not gain an audio engine.
- `integrations/dind/`: DIND host adapter contract for safe probe/decode/encode and render delivery.

## Security and resource rules

- Maximum packet size: 64 MiB; maximum image dimension: 16384; maximum channels: 8.
- Parser input is treated as untrusted. Parse failures return a status; malformed data is not silently accepted.
- Media paths and device access remain host-owned. The codec engine does not execute shell commands, load arbitrary plugins automatically, or access network resources.
- Codec extensions are explicit registrations against ABI version 1; the registry is capped at 64 entries.
