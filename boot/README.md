# DAK boot foundation

This directory contains the repository-owned boot and image-production entry points for the x86-64 Stage 1 path.

| File | Responsibility |
|---|---|
| `limine.conf` | Limine boot menu and kernel image path |
| `limine-toolchain.lock` | Pinned Limine release and integrity metadata |
| `build-iso.sh` | Build the freestanding kernel payload and BIOS/UEFI hybrid ISO |
| `build-release-iso.sh` | Assemble the offline ecosystem release payload and ISO |
| `test-qemu.sh` | Smoke-test BIOS/UEFI boot, exception-table installation, and the boot-local capability/audit initialization marker |

Typical entry points from the repository root:

```sh
bash boot/build-iso.sh --help
bash boot/build-release-iso.sh --help
bash boot/test-qemu.sh --help
```

The ISO build requires GCC, binutils, `xorriso`, `curl`, `tar` and `make`. The QEMU test requires `qemu-system-x86_64`; the UEFI path additionally requires OVMF code and variables images. See each script for its exact arguments and output paths.

The Stage 1 image statically links the bounded capability ledger and event journal. The journal is initialized as boot-local volatile storage and records milestone order; it is not persistent, safe for concurrent writers, or connected to process/syscall authorization.

Building an ISO is not, by itself, proof of a successful boot. The smoke test checks the serial handoff marker, CPU exception-table installation, and the ledger/journal initialization marker in BIOS and UEFI. Hardware support and boot-stage maturity must be reported only from corresponding test evidence.
