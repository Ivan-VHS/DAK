# DAK initramfs

The primary BIOS/UEFI image pipeline uses this directory as the source for a deterministic `newc` CPIO initramfs.

`mkinitramfs.py` uses only the Python standard library. It sorts archive entries, normalizes timestamps through `SOURCE_DATE_EPOCH`, writes the output atomically, and rejects special files, path traversal and unsafe symlinks.

The ISO builder creates the standard mount-point directories (`/dev`, `/proc`, `/sys`, `/run`) and the base layout (`/bin`, `/sbin`, `/etc`, `/home`, `/root`, `/tmp`, `/usr`, `/var`). The tracked `/etc/os-release` identifies the experimental Duck image. Directory modes are normalized; `/tmp` is mode 1777 and `/init` is executable.

The `root/init` script is intended to become the kernel's first userspace process once a future kernel `exec` path is implemented. At the current bring-up milestone the kernel reports the bootloader module list but does not yet unpack CPIO or launch PID 1. The ISO can carry an initramfs module, but it does not claim to reach a functioning desktop.

The Limine configuration passes the archive as the `duck-initramfs` module. The Stage 1 kernel validates its CPIO structure, entry count and a 64 MiB size ceiling before declaring boot success. It does **not** yet unpack the archive, mount a VFS, execute `/init`, or start services. Those require the next kernel milestones: allocator-backed heap, archive extraction, VFS, executable loader, process/address-space support, syscalls and a scheduler.

Build directly:

```sh
python3 native/initramfs/mkinitramfs.py \
  --root native/initramfs/root \
  --output build/initramfs.cpio
```

The main image builder assembles the normalized tree automatically:

```sh
boot/build-iso.sh --work-dir build/duck-boot --output build/Duck-Stage1-x86_64.iso
```
