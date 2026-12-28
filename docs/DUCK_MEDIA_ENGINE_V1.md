# Duck Media Engine v1.1 — native codecs and playback runtime

Duck owns the system media boundary. `media/duckmedia/` is a headless C11 codec/playback library, not a player application. It includes RIFF/WAVE and YUV4MPEG2 demuxers, PCM U8/S16/S24/S32/F32 decoding, raw YUV420P decoding, PCM S16LE WAV mux/encode, gain/resampling, a bounded SPSC audio ring, YUV420P-to-RGBA conversion, and a sink-driven playback session.

## v0.1.1 hardening

- RIFF declared size and every chunk's payload/padding are checked against the real file and container boundary.
- WAV `data` may precede `fmt`; duplicate core chunks and malformed/truncated payloads are rejected.
- Y4M magic delimiters and supported C420 variants are validated; unsupported chroma, overlong/unterminated lines and incomplete frame payloads fail closed.
- Audio/video master-clock samples must be monotonic. Switching master rebases at the current media position to avoid stale-source jumps.
- Regression tests cover malformed and reordered cases.

The engine is compiled as `dak_duckmedia`. Audio output uses a user-space adapter to Duck's PCM endpoint API; video frames use a compositor surface adapter. Physical DMA, device interrupts and hardware lifecycle stay inside their drivers.

There are no windows, player controls, playlists or media-library UI. No FFmpeg or libmpv delegation is used. This remains a native baseline, not feature parity: MP4/MOV/MKV/AVI, H.264/HEVC/AV1/VP9, AAC/MP3/Opus/FLAC, subtitles, network protocols, HDR, multi-stream mux and hardware decode are not yet implemented. Unsupported input returns an explicit error.
