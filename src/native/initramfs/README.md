# Duck early-userspace image

The primary BIOS/UEFI image pipeline uses this directory as the source for a deterministic `newc` CPIO initramfs.

`mkinitramfs.py` uses only the Python standard library. It sorts archive entries, normalizes timestamps through `SOURCE_DATE_EPOCH`, writes the output atomically, and rejects special files, path traversal and unsafe symlinks.

The ISO builder creates the standard mount-point directories (`/dev`, `/proc`, `/sys`, `/run`) and the base layout (`/bin`, `/sbin`, `/etc`, `/home`, `/root`, `/tmp`, `/usr`, `/var`). The tracked `/etc/os-release` identifies the experimental Duck image. Directory modes are normalized; `/tmp` is mode 1777 and `/init` is executable.

The root tree includes `/init`, but no shell or PID 1 is bundled by default. To include a trusted static x86_64 BusyBox, set `BUSYBOX_STATIC` to its path when running `boot/build-iso.sh`; the builder checks that it is ELF64 x86_64 and has no dynamic interpreter, installs it as `/bin/busybox`, and creates `/bin/sh -> busybox`.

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


## Validated file access from the kernel archive

The freestanding C11 validator exposes `initramfs_read_file()` for copying one named regular file into a caller-owned buffer. The function validates the complete archive first, applies the same safe relative-path rules, rejects duplicate names and non-regular entries, checks the destination capacity before copying, and reports the exact byte count. It never follows symlinks or writes to a filesystem.

This is an archive access primitive for the future ELF/PID 1 loader, not an archive extraction or VFS mount. The active Stage 1 path still records archive validation and does not execute `/init`.
