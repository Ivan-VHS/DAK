# FrameForge Studio v1 — Duck native workbench

FrameForge Studio is an optional user-space Qt application built from desktop-native/ui-foundry. It is not part of the freestanding kernel, compositor or privileged service path. Mora can launch it through an explicit native application action after the executable is installed under the trusted DAK release tree.

## v1 authoring surface

- Per-frame raster cels stored independently on up to 64 layers.
- Drawing canvas with round brush, eraser and per-layer cel storage.
- Onion-skin ghosts for the previous and next cel on the active layer.
- Layer transform keyframes: x/y, rotation, x/y scale and opacity.
- Linear, smoothstep and hold interpolation through the C11 core.
- Timeline scrubbing, frame stepping and real-time preview playback.
- FrameForge project JSON save/open using dak.frameforge.project.v1 and atomic QSaveFile writes.
- PNG sequence export at the selected canvas size.
- Optional H.264 MP4 export through a local FFmpeg process, launched with an argument vector and no shell.

## C ABI core

include/dak/frameforge.h and src/frameforge.c expose an allocation-free C11 contract for project bounds validation and deterministic transform evaluation. The core does not allocate, decode images, read files, access the GPU or submit commands. The host owns image/cel memory and rendering.

Bounds: 1–8192 pixels per dimension, at most 33,177,600 pixels per frame, 1–120 FPS, 1–30,000 frames, up to 64 tracks and up to 4,096 transform keyframes per track. The Qt host separately limits decoded raster storage to 512 MiB per project.

## Build

Configure the desktop-native CMake project with BUILD_TESTING enabled, build dak-frameforge-core-tests and dak-frameforge-studio, then run CTest with the frameforge filter. The core library and tests build without Qt. The graphical application is skipped when Qt 6 Widgets/Concurrent is unavailable. PNG export is self-contained; MP4 export is available only when ffmpeg is installed and visible on PATH.

## Security and truth boundaries

- The application runs in the normal user session; no kernel or driver permission is requested.
- Project JSON and embedded PNGs are bounded and validated before becoming the active document.
- FFmpeg is resolved by executable lookup and invoked with fixed arguments, never through cmd.exe, /bin/sh or manifest-supplied commands.
- No automatic FFmpeg download/install, remote renderer, model API, telemetry or device capture occurs.
- Native desktop build, real FFmpeg encode and target-specific Duck session evidence remain separate release gates.
