# DAK boot foundation

This directory contains the repository-owned boot and image-production entry points for the x86-64 Stage 1 path.

| File | Responsibility |
|---|---|
| `limine.conf` | Limine boot menu and kernel image path |
| `limine-toolchain.lock` | Pinned Limine release and integrity metadata |
| `build-iso.sh` | Build the freestanding kernel payload and BIOS/UEFI hybrid ISO |
| `build-release-iso.sh` | Assemble the offline ecosystem release payload and ISO |
| `test-qemu.sh` | Smoke-test a built ISO with BIOS and optional OVMF/UEFI |
| `kernel/console/text_console.*` | Fixed-capacity 80x25 VGA-compatible logical cells and cursor model |
| `kernel/console/framebuffer_console.*` | Bounded ARGB32 rendering of logical text cells into the boot surface |

Typical entry points from the repository root:

```sh
bash boot/build-iso.sh --help
bash boot/build-release-iso.sh --help
bash boot/test-qemu.sh --help
```

The ISO build requires GCC, CMake, Ninja, binutils (`readelf`), Python 3, `xorriso`, `curl`, `tar`, `sha256sum`, `find`, `make`, `dosfstools` (`mkfs.fat`) and `mtools` (`mmd`, `mcopy`). The QEMU test requires `qemu-system-x86_64`; the UEFI path additionally requires OVMF code and variables images. See each script for its exact arguments and output paths.

The Stage 1 diagnostic console uses an 80x25 VGA-compatible character/attribute model rendered through the validated Limine 32-bpp RGB framebuffer and the existing compositor. It does not map the legacy `0xB8000` text buffer. If the framebuffer is absent or not supported by this renderer, the same bounded text state is dumped to the serial console. This is boot diagnostics, not a production terminal, VT subsystem or keyboard driver.

Building an ISO is not, by itself, proof of a successful boot. The smoke test checks the serial handoff marker and CPU exception-table installation. Hardware support and boot-stage maturity must be reported only from corresponding test evidence.
