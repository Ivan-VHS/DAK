# Installation — Noi 1.5.2

Noi uses FFplay/FFmpeg as its playback backend. MPV is not required. This source archive contains the application source and platform build recipes; it does not include a prebuilt Windows executable or OS installer.

## Source installation

Install Python 3.10+, Tkinter and a local FFmpeg distribution with `ffplay`, `ffmpeg` and preferably `ffprobe`.

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -e .
python -m noi
```

On Debian/Ubuntu: `sudo apt install python3 python3-venv python3-tk ffmpeg`.

## Native C++20 core

```bash
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native --output-on-failure
```

The C++ core does not require Qt6. The shipping GUI remains Python/Tk; Qt6 Widgets/QML, ImGui and Slint are reference prototypes, not active frontends in this build.

## Platform packaging

- **Windows:** run `Build-Noi-Windows.cmd` on Windows with Python 3.10+, Inno Setup and a complete FFmpeg `bin` directory in `NOI_FFMPEG_DIR`.
- **macOS:** install FFmpeg (`brew install ffmpeg`) or provide a private bundle. DMG creation/signing is a native macOS build step.
- **Linux:** use the scripts in `packaging/linux/` to build a package on the target distribution. FFmpeg, Python/Tk and SDL2 runtime are required.

## Offline verification

```sh
python -m noi --version
python -m noi --self-check
python -m noi --studio-plan
python -m noi --feature-catalog
python -m noi --release-check
```
