# DAK ANTHEM PC Installer

Cross-platform desktop host tool for installing a signed DAK ANTHEM mobile-OS bundle to an explicitly qualified Android device. The UI uses Python's standard-library Tkinter; device transport uses Google's Android Platform Tools (adb and fastboot).

## Current state

The installer source and Windows packaging script are present. **No device is release-qualified yet**: devices.v1.json intentionally starts with an empty devices array, and trusted-keys.v1.json intentionally contains no trusted release keys. Therefore this source build can discover Android devices and reject/inspect package state, but it cannot flash a phone until maintainers publish a release key, a signed bundle and a model-specific profile with verified boot-menu and recovery evidence.

This is not a universal phone flasher. A port is approved per exact manufacturer, model, device codename, SoC, firmware baseline and partition map. iOS devices are outside the Android Platform Tools installation path.

## Run from source

Python 3.10+ and Android Platform Tools are required. On Windows, install the official Android SDK Platform Tools and add their directory to PATH, or set DAK_PLATFORM_TOOLS to that directory. DAK_ADB_PATH and DAK_FASTBOOT_PATH can override the individual executables.

~~~sh
python -m venv .venv
# Windows: .venv\Scripts\activate
# Linux/macOS: source .venv/bin/activate
python -m pip install -r requirements.txt
python launcher.py
~~~

The desktop window includes **DOWNLOAD DAK / ANTHEM**. It reads the official release catalog, labels older artifacts as archival, and downloads the selected item only after choosing a destination. The download center does not invoke ADB/fastboot or alter a device.

Connect a test phone with USB debugging enabled and accept its RSA debugging prompt. Select the ADB device and use ENTER FASTBOOT only after saving important data. Bootloader unlocking is a separate manufacturer-controlled step and is not performed by this tool.

## Windows executable

Run build-windows.ps1 from PowerShell. PyInstaller output is written to dist/DAK-ANTHEM-Installer/. This produces a host executable, not a phone firmware image. The executable is not a production release until signed packages and qualified device profiles exist.


## Unified release downloader

The desktop host tool can list and download official DAK release assets without
opening a disk or sending commands to a connected phone. It accepts only
published DAK release assets named `.iso`, `.iso.zst` or `.dakbundle`,
requires the SHA-256 digest exposed by the GitHub Releases API, streams into a
temporary file, verifies the byte count and digest, then atomically publishes
the completed download. It refuses path-like asset names, unknown hosts,
untrusted redirects, missing digests, oversized files and accidental overwrite.

Run it from this directory:

```sh
python download_manager.py
python download_manager.py --download DAK-ANTHEM-release.dakbundle --out ../../downloads
```

Older release assets are labelled **ARCHIVAL** and are not downloadable unless
`--allow-archival` is explicitly supplied. This prevents an older preview ISO
from being presented as the current DAK release when the newest release has no
binary assets. The downloader never executes an image, flashes a phone, writes
a partition, changes a boot slot or reboots a device.

A GitHub SHA-256 digest detects transport corruption; it is not a publisher
signature. A downloaded `.dakbundle` must still pass the existing Ed25519
trust-store verification, and Android native deployment remains disabled until
a trusted release key, signed image bundle, exact physical-device profile and
recovery/boot qualification are all published. The current trust store and
device matrix intentionally contain no release keys or qualified phones.


## Signed bundle format

A .dakbundle is a ZIP archive with exactly these logical entries:

- manifest.json — UTF-8 JSON using dak-anthem.os-bundle.v1;
- manifest.sig — UTF-8 JSON with key_id and signature_ed25519 (base64);
- one image per declared partition under images/.

The Ed25519 signature covers the exact bytes of manifest.json. The verification key must already exist in trusted-keys.v1.json; the archive cannot introduce its own trusted key. Each image declares its partition, archive path, byte size and SHA-256 digest. Bundle paths, entry count, uncompressed size, image size, duplicate paths, symlinks, partition names and unreferenced files are checked before device writes.

Illustrative manifest shape (not a real firmware package):

~~~json
{
  "contract": "dak-anthem.os-bundle.v1",
  "version": 1,
  "product": "DAK ANTHEM",
  "release": "0.1.0-device-preview",
  "device_codename": "qualified-device-codename",
  "soc": "qualified-soc",
  "install_mode": "dual_boot",
  "partition_images": [
    {
      "partition": "boot",
      "path": "images/boot.img",
      "sha256": "<64 lowercase hexadecimal characters>",
      "size": 123456
    }
  ]
}
~~~

Do not copy the illustrative values into a release manifest. Release keys must be generated and protected by the release owner; private signing keys must never be committed to this repository or placed in CI logs.

## Shared platform route policy

`mobile-os/native/src/delivery_gate.c` provides a strict C11 route selector for desktop x86_64, Android ARM64, iOS and unknown platforms. `policy/specs/mobile/delivery_gate.rpr` mirrors the decision contract. Both require exact device/recovery/boot authorization for the native Android path and never grant physical-write authority. Their test vectors run in CTest and the Reaper tree-walk/VM CI lanes.

## Device qualification contract

Every devices.v1.json profile must have:

- exact manufacturer, model, codename, SoC and fastboot product;
- status: release-verified after physical test evidence exists;
- install_mode: dual_boot and a per-partition map with {slot} placeholders;
- boot_menu_status: release-verified for a real on-device operating-system selector;
- rollback_status: release-verified for a tested recovery path;
- verified active-slot detection and an exact vendor firmware baseline.

The installer writes only mapped images to the inactive A/B slot after a second confirmation. It never unlocks the bootloader, erases/wipes userdata, activates the new slot, or reboots automatically. If a write fails, the original active slot remains selected; follow the device's documented recovery process before retrying.

Do not add a device profile on the basis of an emulator, a generic chipset match or a successful C11 host test. Add it only after the exact physical device, full boot chain, boot menu, update and rollback path have been validated.

## Tests

~~~sh
python -m unittest discover -s tests -v
python -m py_compile launcher.py bundle.py platform_tools.py download_manager.py
~~~

The tests build temporary signed archives with a disposable test key. That key is not an official release key and must not be copied into the production trust store.
