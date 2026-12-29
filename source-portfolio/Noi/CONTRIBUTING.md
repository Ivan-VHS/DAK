# Contributing

1. Keep playback controls connected to a real `FFmpegPlayer` command or a bounded local workflow. Do not reintroduce MPV IPC.
2. Keep FFmpeg filter recipes valid and verify them with actual `ffmpeg` CLI smoke tests when possible.
3. Do not label GLSL assets, AI models, HDR precision or hardware features as active unless the current playback/compositor backend executes them.
4. Keep user mods data-only and bounded; no arbitrary executable hooks.
5. Preserve offline-first behavior and zero telemetry.
6. Run `python -m pytest -q`, `python -m noi --self-check`, and `python -m noi --release-check` before packaging.
