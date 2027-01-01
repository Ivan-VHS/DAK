# Duck Universal Loader — core source snapshot

This directory contains the selected, portable core of the Duck package loader.

## Included
- `scripts/dak_loader.py` — Python 3.10+ CLI for HTTPS bundle retrieval, integrity checks, offline validation and zero-write dry-run planning.
- `native/dak_host_probe.c` — privacy-conscious C11 host descriptor.
- `rpr/mobile_os_launch_core.rpr` — Reaper flow specification.
- `config/target_matrix.example.json` — download-only example profile.
- `docs/LAUNCH_SAFETY_AND_RECOVERY.md` — safety boundaries, verification and recovery notes.

## Safety boundary
This is a package downloader and validator, not a device flasher or universal installer. It does not unlock bootloaders, write partitions, alter slots, or install operating systems. Real device operations remain disabled unless a specific hardware profile and separately reviewed backend exist.

The CLI keeps the existing product identifiers `DAK` and `DAK_ANTHEM` for compatibility with manifests. Those identifiers are not a replacement for the Duck product name.

## Quick check
```sh
python3 scripts/dak_loader.py info
cc -std=c11 -Wall -Wextra -Werror -pedantic native/dak_host_probe.c -o /tmp/dak-host-probe
/tmp/dak-host-probe
```

## Import scope
This commit contains the core source and operating guidance listed above. The original 21-entry package archive also contains additional tests, schemas, wrappers and CI files; compiled host binaries and Python cache files were deliberately excluded. The complete archive passed its 10 Python unit tests and the C11 probe was compiled with strict warnings during import validation.
