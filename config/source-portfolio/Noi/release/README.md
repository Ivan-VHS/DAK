# Noi 1.5.2 — installable artifacts

This folder contains built application packages from the 1.5.2 source tree:

- `noi_video_player-1.5.2-py3-none-any.whl` — pure Python wheel. Requires Python 3.10+, Tk, Pillow and FFmpeg/FFplay available on the host.
- `Noi-1.5.2-amd64.deb` — Debian/Ubuntu source application package. It installs the Python application under `/opt/noi/src`, a `/usr/bin/noi` launcher, desktop entry and icon. Dependencies include Python 3.10+, python3-tk, python3-pil and FFmpeg.

Install the Debian package:

```bash
sudo apt install ./release/Noi-1.5.2-amd64.deb
noi
```

Install the wheel into an existing Python environment:

```bash
python -m pip install ./release/noi_video_player-1.5.2-py3-none-any.whl
python -m noi
```

The Linux package and wheel are built artifacts, not Windows executables. Windows `Noi.exe` and Inno Setup installer are built on Windows using `Build-Noi-Windows.cmd` and the complete FFmpeg shared runtime.
