# DAK Package Manager (`dakpkg`)

`dakpkg.py` is the dependency-free package-store entry point for DAK. New immutable package versions are stored below `/opt/dak/packages`; the canonical installed-file registry is `/var/lib/dakpkg/installed.json`. Existing `/opt/duckos` payloads and `/var/lib/duckpkg` registries remain readable during migration and are not deleted when the registry is copied.

## Archive format

A package is a `tar` or `tar.gz` archive with:

- `manifest.json` at its root;
- regular files below `payload/`;
- a `files` object mapping each relative payload path to its lowercase SHA-256 digest.

Example manifest:

```json
{
  "name": "hello",
  "version": "1.0.0",
  "files": {
    "usr/bin/hello": "REPLACE_WITH_64_HEX_SHA256"
  }
}
```

The installer rejects absolute paths, traversal, duplicate entries, links, device nodes and unlisted files. It verifies every file before publishing the staged version directory. There are no package scripts, shell hooks or automatic privilege escalation.

## Commands

```sh
python3 native/pkg/dakpkg.py --root ./rootfs list
python3 native/pkg/duckpkg.py --root ./rootfs install hello.tar.gz
python3 native/pkg/duckpkg.py --root ./rootfs verify hello
python3 native/pkg/duckpkg.py --root ./rootfs remove hello 1.0.0
```

The original `duckpkg.py` remains a compatibility implementation entry point. The canonical command is `dakpkg.py`; `DAK_ROOT` selects the root filesystem. `DUCKOS_ROOT` is accepted only as a transitional environment-variable alias.

## Release limitation

SHA-256 protects against accidental corruption and detects payload/manifest mismatches. It does **not** authenticate who published an archive when an attacker can replace both the archive and its manifest. Signed repository metadata, key rotation, dependency solving, version constraints, rollback policy, service activation and atomic system upgrades are not implemented yet. Do not use this prototype as a privileged production package manager.
