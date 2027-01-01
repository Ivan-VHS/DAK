# Building executable releases

Native build jobs run on each target operating system. Noi's playback runtime is FFplay/FFmpeg, not MPV.

Windows requires a complete FFmpeg distribution containing `ffplay.exe`, `ffmpeg.exe`, `ffprobe.exe` and dependent DLLs. Set `$env:NOI_FFMPEG_DIR` to that `bin` directory before running `Build-Noi-Windows.cmd`. The build fails rather than producing a launcher without its decoder runtime.

Linux packages declare `ffmpeg` as a runtime dependency. macOS bundles may use a private FFmpeg `bin` directory or an explicitly documented system installation.

## Native C++20 core

The optional dependency-light processing core is built independently from the Python/Tk application:

```sh
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native --output-on-failure
```

Qt6 is not required by this core. Set `-DNOI_WITH_QT6_WIDGETS=ON` only on a host with Qt 6.5+ Widgets installed; this archive does not claim a Qt6 frontend binary.
