# Duck Universal Loader

Cross-platform downloader and verifier for Duck and Duck Anthem release bundles.

## Scope

This tool retrieves release artifacts over HTTPS, checks manifest structure, exact byte sizes and SHA-256 digests, and writes an audit report. It supports Windows, macOS, Linux and Android/Termux with Python 3.10+ and the Python standard library.

**It is not a device flasher or installer.** It does not unlock bootloaders, write device partitions, modify slots, touch NVRAM/modem/calibration areas, or bypass Secure Boot. The supplied target profile is download-only. Device installation remains disabled.

## Quick start

```sh
python3 scripts/duck_loader.py info
python3 scripts/duck_loader.py download --product Duck --manifest-url https://YOUR_RELEASE_HOST/DUCK/launch_bundle.json --output ./downloads --allow-unsigned-dev
```

The `--allow-unsigned-dev` option is only for bundles explicitly classified as `UNSIGNED_DEV_ONLY`. Bundles requiring signature verification are rejected until a publisher trust policy is configured.

Offline verification:

```sh
python3 scripts/duck_loader.py verify --manifest ./downloads/Duck/VERSION/launch_bundle.json --root ./downloads/Duck/VERSION --allow-unsigned-dev
```

Allowlist planning (zero device mutations):

```sh
python3 scripts/duck_loader.py plan --manifest ./downloads/Duck/VERSION/launch_bundle.json --root ./downloads/Duck/VERSION --matrix config/target_matrix.example.json --target-id download-only-host --mode dry_run --report ./downloads/Duck/VERSION/launch_report.json
```

## Repository layout

- `scripts/duck_loader.py` — Python CLI and validation logic.
- `scripts/validate_launch_bundle.py` — convenience entry point for offline verification.
- `rpr/mobile_os_launch_core.rpr` — flow-first Reaper specification.
- `native/duck_host_probe.c` — portable C11 host descriptor; does not collect serial numbers.
- `config/`, `schemas/`, `manifests/` — example configuration and JSON contracts.
- `tests/` — negative and positive unit tests.
- `docs/LAUNCH_SAFETY_AND_RECOVERY.md` — safety boundaries and recovery guidance.

## Local checks

```sh
python3 -m unittest discover -s tests -v
python3 -m py_compile scripts/duck_loader.py scripts/validate_launch_bundle.py
cc -std=c11 -Wall -Wextra -Werror -pedantic native/duck_host_probe.c -o duck-host-probe
./duck-host-probe
```
