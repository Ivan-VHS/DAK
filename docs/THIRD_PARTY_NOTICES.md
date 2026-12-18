# Third-party notices — DAK

This file records the limited external material that remains intentionally present in the DAK build or its protocol boundary.

## Limine boot protocol ABI subset

The declarations in `include/duck/limine_abi.h` include a reduced compatibility subset of the public Limine protocol interface: request identifiers, marker values, and binary structure layouts required by the DAK boot path.

- Upstream project: https://github.com/Limine-Bootloader/limine-protocol
- Source commit: `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157`
- Source file: `include/limine.h`
- Source blob: `7fc9df9f358cf98f5f5a97e7c6daa5a9054df015`
- Original copyright: Copyright (C) 2022-2026 Mintsuki and contributors.
- License: 0BSD for the protocol declaration material.

The complete upstream header is not included in this repository. The DAK header keeps only the protocol elements consumed by the current boot code and adds DAK-specific compile-time layout assertions.

### 0BSD notice

Permission to use, copy, modify, and/or distribute this software for any purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

## Limine bootloader binary

The Stage 1 ISO build fetches the Limine v12.11.1 binary release from https://github.com/Limine-Bootloader/Limine/releases/tag/v12.11.1, verifies its pinned SHA-256 digest in `boot/limine-toolchain.lock`, and copies the release COPYING text into the generated ISO. The loader is an external build-time dependency and is not claimed as DAK-authored material.

## Beelzebub

No Beelzebub source or downstream patch is distributed in this repository after the copyright cleanup. The former patch was removed because it targeted an upstream project whose LICENSE at the recorded base commit is GNU GPL-3.0.
