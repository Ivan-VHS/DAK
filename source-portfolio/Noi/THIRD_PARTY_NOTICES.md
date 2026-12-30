# Third-party notices

## FFmpeg / FFplay / FFprobe

Noi's playback backend launches FFplay from an FFmpeg distribution. FFmpeg provides demuxing, decoding, media filters and the SDL video/audio output path. The Noi source archive does not redistribute a system FFmpeg installation by default. Platform packagers may bundle a caller-supplied FFmpeg `bin` distribution.

FFmpeg licensing depends on the exact build configuration and enabled components (LGPL or GPL, among other obligations). When bundling, the distributor must preserve the supplier's license files, configuration/build information and required corresponding-source notices. Do not assume all FFmpeg builds have the same license.

Upstream: https://ffmpeg.org/ and https://ffmpeg.org/legal.html

## Python

Python is distributed under the PSF license. https://docs.python.org/3/license.html

## Packaging dependencies

PyInstaller, Inno Setup, `dpkg-deb`, and platform packaging tools have their own licenses. They are build-time tools, not Noi media runtimes.

**Release gate:** review the precise licenses of every third-party binary actually included in each platform release. This notice is informative and is not a substitute for that review.
