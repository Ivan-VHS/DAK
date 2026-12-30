# Format and codec matrix — v0.1.1

| Operation | Input / output | Status |
|---|---|---|
| Demux | RIFF/WAVE PCM | Implemented; RIFF/chunk/pad bounds validated |
| Demux | YUV4MPEG2 with C420 chroma | Implemented; strict magic, chroma and frame-bound validation |
| Decode | PCM U8 / S16LE / S24LE / S32LE / F32LE | Implemented and tested |
| Decode | Raw YUV420P | Implemented and tested |
| Encode + mux | PCM S16LE in RIFF/WAVE | Implemented and tested |
| Convert | YUV420P to RGBA8, BT.601 limited range | Implemented and tested |
| Process | F32 gain, linear resampling, bounded SPSC ring | Implemented and tested |
| Playback | Headless session, sink callbacks, pause/resume, seek, monotonic clock source switching | Implemented and tested |
| Containers | MP4, MOV, Matroska, AVI, MPEG-TS, WebM | Not implemented yet |
| Video codecs | H.264/AVC, HEVC, AV1, VP9, MPEG-2, ProRes | Not implemented yet |
| Audio codecs | AAC, MP3, Opus, Vorbis, FLAC, AC-3 | Not implemented yet |
| Other | Subtitles, network ingest, HDR/10-bit, hardware decode, multi-track mux | Not implemented yet |

Unsupported formats fail closed; file extensions are not used as evidence of format support.
