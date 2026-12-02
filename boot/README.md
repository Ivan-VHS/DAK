# DAK boot foundation

This directory contains the repository-owned boot and image-production entry points for the x86-64 Stage 1 path.

| File | Responsibility |
|---|---|
| `limine.conf` | Limine boot menu and kernel image path |
| `limine-toolchain.lock` | Pinned Limine release and integrity metadata |
| `build-iso.sh` | Build the freestanding kernel payload and BIOS/UEFI hybrid ISO |
| `build-release-iso.sh` | Assemble the offline ecosystem release payload and ISO |
| `test-qemu.sh` | Smoke-test a built ISO with BIOS and optional OVMF/UEFI |

Typical entry points from the repository root:

```sh
bash boot/build-iso.sh --help
bash boot/build-release-iso.sh --help
bash boot/test-qemu.sh --help
```

The ISO build requires GCC, binutils, `xorriso`, `curl`, `tar` and `make`. The QEMU test requires `qemu-system-x86_64`; the UEFI path additionally requires OVMF code and variables images. See each script for its exact arguments and output paths.

Building an ISO is not, by itself, proof of a successful boot. The smoke test checks the serial handoff marker and CPU exception-table installation. Hardware support and boot-stage maturity must be reported only from corresponding test evidence.
