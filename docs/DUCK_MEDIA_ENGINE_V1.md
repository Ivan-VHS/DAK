# Duck Media Engine v1 — native codecs and playback runtime

Duck owns the system media boundary. `media/duckmedia/` adds a headless C11 codec/playback library rather than a player application. It contains RIFF/WAVE and YUV4MPEG2 demuxers, PCM U8/S16/S24/S32/F32 decoding, raw YUV420P decoding, PCM S16LE WAV mux/encode, audio gain/resampling, a bounded SPSC audio ring, YUV420P-to-RGBA conversion, timestamp/master-clock primitives and a sink-driven playback session.

The engine is compiled as `dak_duckmedia` by the root DAK CMake build. Audio output is connected through a user-space adapter to the existing Duck PCM device API; video frames are submitted through a compositor surface adapter. Physical DMA, device interrupts, and hardware lifecycle stay inside their drivers.

The engine intentionally has no windows, player controls, playlists or media-library UI. It does not silently call FFmpeg or libmpv. Its current format set is a native baseline, not complete FFmpeg/mpv feature parity: MP4/MOV/MKV/AVI, H.264/HEVC/AV1/VP9, AAC/MP3/Opus/FLAC, subtitles, network protocols, HDR, multi-stream mux and hardware decode are not yet implemented. Unsupported input returns an explicit error.

Build evidence is provided by the standalone source package's CMake/CTest and sanitizer runs. Hardware output is not marked operational until a real Duck endpoint adapter and driver are integrated and qualified.
