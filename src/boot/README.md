# DAK boot foundation

This directory contains the repository-owned boot and image-production entry points for the x86-64 Stage 1 path.

| File | Responsibility |
|---|---|
| `limine.conf` | Limine boot menu and kernel image path |
| `limine-toolchain.lock` | Pinned Limine release and integrity metadata |
| `build-iso.sh` | Build the freestanding kernel payload and BIOS/UEFI hybrid ISO |
| `build-release-iso.sh` | Assemble the offline ecosystem release payload and ISO |
| `test-qemu.sh` | Smoke-test BIOS/UEFI boot, exception-table installation, capability/audit initialization, initramfs validation and the one-shot DABI64 Ring 3 process |

Typical entry points from the repository root:

```sh
bash boot/build-iso.sh --help
bash boot/build-release-iso.sh --help
bash boot/test-qemu.sh --help
```

The ISO build requires GCC, CMake, Ninja, binutils (`readelf`), Python 3, `xorriso`, `curl`, `tar`, `sha256sum`, `find`, `make`, `dosfstools` (`mkfs.fat`) and `mtools` (`mmd`, `mcopy`). The QEMU test requires `qemu-system-x86_64`; the UEFI path additionally requires OVMF code and variables images. See each script for its exact arguments and output paths.

The Stage 1 image statically links the bounded capability ledger, event journal and newc initramfs validator. The ISO carries a reproducible early-userspace CPIO archive built from `native/initramfs/root`; the Limine handoff names it `duck-initramfs`, and the kernel validates its bounded structure before printing the boot-success marker. An optional trusted static x86_64 BusyBox can be supplied through `BUSYBOX_STATIC` to add `/bin/sh`. The journal is initialized as boot-local volatile storage and records milestone order; it is not persistent, safe for concurrent writers, or connected to process/syscall authorization.

Building an ISO is not, by itself, proof of a successful boot. The smoke test checks the serial handoff marker, CPU exception-table installation, ledger/journal initialization and `initramfs=newc-validated` marker in BIOS and UEFI. Hardware support and boot-stage maturity must be reported only from corresponding test evidence.

The QEMU Stage 1 path now maps one private user stack page, constructs a bounded DABI64 v1 initial `argc`/`argv`/`envp` layout, and launches an embedded smoke ELF as a one-shot PID 1. The smoke process validates its argument and environment strings from Ring 3, writes a success marker through DABI64, exits, and leaves the test kernel halted. This is an executable process-boundary test, not a general-purpose process manager or production init. The kernel still does not unpack or mount the CPIO archive, use it as the executable namespace, or run a persistent service supervisor that launches Mora.
