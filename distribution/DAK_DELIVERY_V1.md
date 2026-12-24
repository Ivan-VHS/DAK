# DAK Delivery Center v1

The delivery center is a read-only release discovery and verified-download layer for the DAK ecosystem. It does not flash devices, unlock bootloaders, write disks, install firmware or silently execute downloaded programs.

## Components

- \`distribution/download-catalog.v1.json\` is the release/target policy source. \`dak/download-catalog.v1.json\` is the packaged runtime copy; \`tests/test_delivery.py\` requires byte-for-byte equality.
- \`dak/delivery.py\` discovers GitHub Releases, enforces the publisher/repository allowlist, rejects non-HTTPS or unexpected hosts, applies asset/size limits and verifies the GitHub publisher SHA-256 digest before atomically publishing a completed file.
- \`dak/delivery_cli.py\` exposes the host command line.
- \`native/delivery/\` contains a portable C11 compatibility policy for desktop preview, PWA, Android package and firmware decisions. It is a host policy library, not kernel authority.
- \`dak/system/delivery.rpr\` and \`tests/delivery_policy.rpr\` express the same surface policy in Reaper source. They do not perform privileged operations.
- \`mobile-dak/downloads.html\` and \`downloads.js\` are the DAK ANTHEM download-centre screen. It only lists assets that GitHub Releases actually publishes.

## CLI

From the repository root (Python 3.10+; standard library only):

\`\`\`sh
python -m dak.delivery_cli list
python -m dak.delivery_cli list --include-prereleases
python -m dak.delivery_cli download dak-desktop --output downloads
python -m dak.delivery_cli download dak-anthem-android --output downloads
python -m dak.delivery_cli --help
\`\`\`

The Android command remains unavailable until a matching \`dak-anthem-v*\` release publishes a signed APK. The PWA is a hosted web app, not a downloadable ROM. ROM delivery is disabled until a specific phone profile is qualified.

Install the project package and command entry point with \`python -m pip install .\`; then use \`dak-download list\` and \`dak-download download <product-id>\`. The catalog is included in the wheel.

## Current target matrix

| Surface | Available target | Meaning |
|---|---|---|
| DAK desktop image | x86-64 PC, BIOS/UEFI boot preview | Experimental boot test only; not a complete daily-driver installer |
| DAK ANTHEM Android | Android API 26+, \`arm64-v8a\` / \`x86_64\` | Native companion APK after a signed release is published |
| DAK ANTHEM PWA | Browser with HTTPS/localhost and Service Worker | Installable web shell; leaves the host OS unchanged |
| DAK ANTHEM native ROM | No target yet | Disabled until manufacturer/model/codename/SoC, boot chain, vendor support and recovery are qualified |

Other architectures and devices can be added only with a named target profile, real release asset, build evidence and corresponding tests. “Any device” is a discovery goal, not a promise that one firmware image can boot everywhere.

## Verification

\`\`\`sh
python -m unittest discover -s tests -p 'test_delivery.py' -v
cmake -S native/delivery -B build/dak-delivery -DCMAKE_BUILD_TYPE=Release
cmake --build build/dak-delivery --parallel
ctest --test-dir build/dak-delivery --output-on-failure
node --check mobile-dak/downloads.js
\`\`\`

The GitHub Actions workflow \`.github/workflows/dak-delivery-downloader.yml\` runs those narrow checks. Reaper execution must additionally pass the repository's \`.rpr\` checker and is tracked separately from the Python/C11 checks.
