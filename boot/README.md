# DAK boot foundation

This directory contains the boot-image configuration and the scripts used to assemble and smoke-test the current x86_64 stage-1 boot path.

## Files

- `limine.conf` — bootloader entries and the serial-console configuration.
- `limine-toolchain.lock` — pinned bootloader toolchain source and checksum metadata.
- `build-iso.sh` — builds a stage-1 ISO, verifies the pinned archive, compiles the freestanding boot objects and assembles the image.
- `build-release-iso.sh` — validates the repository's pinned project sources, builds the native tools, assembles the offline release payload and produces a release image.
- `test-qemu.sh` — runs bounded BIOS and optional UEFI QEMU smoke tests and checks for the expected boot handoff markers.

## Safety and reproducibility

- Build scripts write only to their selected work/output directories and the requested image path.
- The bootloader archive is checksum-verified against the committed toolchain lock before use.
- QEMU smoke tests are time-bounded and operate on an explicitly supplied image.
- A successful stage-1 smoke test proves only the tested boot path and machine profile; it does not establish complete hardware support or a production-ready OS.
- Firmware changes, physical-device writes and host driver installation are outside this boot workflow.
