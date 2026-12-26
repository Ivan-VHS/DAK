# Duck boot/install release gates

## Evidence labels

- specified: contract or plan exists.
- implemented: source exists behind the documented boundary.
- tested: a repeatable automated test covers the behavior.
- integrated: the source participates in the boot/runtime path.
- release-verified: the installed system passes the end-to-end QEMU matrix.

## Current branch evidence

| Gate | State | Evidence |
|---|---|---|
| GPT layout writer | tested | Primary/backup GPT CRC verification and protective MBR unit test |
| EFI staging | tested | Fallback path file-copy unit test |
| Block dispatch | tested | C11 memory-backed bounds and read-only tests |
| VFS routing | tested | C11 longest-prefix routing, path rejection, unmount and read-only tests |
| PID 1 source | implemented | Initramfs shell supervisor candidate; not executable by current kernel |
| AHCI/NVMe | specified | No PCI/AHCI/NVMe hardware driver in this change |
| FAT32 / root FS | specified | No on-disk filesystem driver/formatter in this change |
| BIOS / UEFI boot | prior Stage 1 only | Existing tests verify Stage 1 entry, not installation |
| Installed-disk reboot | not implemented | Requires runtime, drivers and a real filesystem |
| Reproducible ISO | not verified | Must compare clean build outputs from the same commit and epoch |

The only truthful release label until the full gates pass is Stage 1 Preview
with experimental disk-provisioning and storage/VFS contracts.
