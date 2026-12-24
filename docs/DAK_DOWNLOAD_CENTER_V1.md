# DAK Download Center v1

## Purpose

One download-only entry point for the DAK x86_64 boot image, DAK ANTHEM Android companion and DAK ANTHEM web shell. The page and CLI discover real GitHub Releases assets at runtime; they do not infer binary availability from source tags or CI debug artifacts.

## Components and language ownership

- **Reaper** — canonical device/artifact eligibility policy in \`policy/specs/system/download_center.rpr\`.
- **C11** — a small native admission contract in \`include/dak/download_center.h\` and \`native/download_center/\`. It has no device access.
- **Python 3** — host CLI in \`tools/dak_setup.py\`; discovers releases, downloads an asset into a user-selected directory, and atomically publishes it only after SHA-256 verification.
- **JavaScript / HTML / CSS** — browser download center in \`portal/downloads/\`.
- **Node.js** — deterministic PWA assembly in \`tools/build_download_portal.mjs\`.
- **CMake / JSON / Markdown** — build, task record and documentation.

Reaper remains the canonical policy language; C11 owns the bounded native check. Python and JavaScript are host adapters, not replacements for kernel or driver logic.

## Compatibility matrix

| Target | DAK image | DAK ANTHEM native APK | DAK ANTHEM PWA |
|---|---|---|---|
| PC x86_64 | Experimental BIOS/UEFI image when published with a checksum | Not a desktop package | Yes, in a supported browser |
| Android ARM64 | Not supported | Signed release APK only, if published | Yes, in a supported browser |
| Android x86_64 | Not supported | Signed release APK only, if published | Yes, in a supported browser |
| iPhone / iPad | Not supported | Not compatible; no IPA is published | Yes, via browser / Add to Home Screen |
| Other / unknown | No native artifact offered | No native artifact offered | Only when a supported browser is available |

An Android ABI is not guessed from an unknown or 32-bit device. User-Agent detection only preselects a profile; the user can correct it. Unknown architecture never unlocks a native download.

## Release discovery

The browser reads public Releases metadata from \`Ivan-VHS/DAK\`. It offers only:

1. DAK \`.iso\` or \`.iso.zst\` files with a GitHub SHA-256 asset digest or checksum sidecar.
2. DAK ANTHEM \`.apk\` files from \`dak-anthem-v*\` releases with the same checksum evidence. The release workflow requires protected keystore secrets and creates signed APK/AAB artifacts. A debug APK in workflow artifacts is not a public release.
3. The PWA hosted at \`/anthem/\` after the static site build copies the maintained mobile web shell and its CSS dependencies into the Vercel output directory.

The current public release state may include an older experimental ISO preview and no signed Android APK. The page reflects that state dynamically and never invents a package URL. A checksum is byte-integrity evidence; it is not itself a cryptographic publisher signature.

## Commands

From the repository root:

~~~sh
python tools/dak_setup.py platform
python tools/dak_setup.py catalog
python tools/dak_setup.py download dak-iso
python tools/dak_setup.py download anthem-apk
python tools/dak_setup.py pwa
~~~

The CLI downloads only. It refuses an artifact without a verifiable SHA-256, writes to a per-user Downloads directory by default, streams to a temporary \`.part\` file, verifies the completed bytes, and then atomically renames the file. It never opens block devices, flashes storage, elevates privileges or executes downloaded content.

For the local PWA preview:

~~~sh
python -m http.server 8000
~~~

Open \`http://localhost:8000/mobile-dak/\`. For the hosted route, deploy the repository's \`portal/\` output; the Vercel build command assembles \`/anthem/\` from the same maintained PWA sources.

## Verification

~~~sh
cmake -S native/download_center -B build/download-center -DBUILD_TESTING=ON
cmake --build build/download-center --parallel
ctest --test-dir build/download-center --output-on-failure
python -m unittest discover -s tests -p "test_dak_setup.py" -v
node --check portal/downloads/app.js
node tools/build_download_portal.mjs
~~~

C and Reaper tests exercise platform mismatch, unknown architecture, missing publication, missing checksum, missing signature, PWA availability and prohibited destructive operations. Python tests cover release asset selection and checksum parsing without live network access.

## Deliberate limits

- This is not a universal phone firmware flasher.
- The DAK kernel image is currently an experimental x86_64 Stage 1 BIOS/UEFI image; it does not yet provide a complete daily-use OS.
- DAK ANTHEM Android is a companion application. It does not replace Android, dual-boot on arbitrary phones or bypass a bootloader.
- iOS permits the browser PWA route only; no iOS firmware, IPA or second operating system is published here.
- There is no raw disk writer, partitioner, bootloader unlocker, driver installer or unattended installer in this Download Center.
- Physical-device support must be qualified per exact model, firmware, bootloader state, ABI, storage layout and recovery route before any future installation tool is introduced.
