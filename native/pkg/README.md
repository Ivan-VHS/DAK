# DAK Package Manager (`dakpkg`)

`dakpkg.py` is the dependency-free package-store entry point for DAK. New immutable package versions are stored below `/opt/dak/packages`; the canonical installed-file registry is `/var/lib/dakpkg/installed.json`. Existing `/opt/duckos` payloads and `/var/lib/duckpkg` registries remain readable during migration and are not deleted when the registry is copied.

## `dak-app` — IVHS user-space application broker

`dak/packages/app_install.py` and the C11 `dak_app_install_policy` library implement the DAK host-side IVHS application-install contract. It uses per-user application data, GitHub artifact provenance verification, exact user approval, bounded archive extraction, immutable versions, registry verification and rollback.

Build the C11 admission policy with the repository's top-level CMake build. The Python broker refuses installation when the native policy library cannot be loaded.

See [IVHS application installation on DAK](../../docs/IVHS_APP_INSTALLER_V1.md).

## `duckpkg.py` — legacy rootfs package-store prototype

The installer rejects absolute paths, traversal, duplicate entries, links, device nodes and unlisted files. It verifies every file before publishing the staged version directory. There are no package scripts, shell hooks or automatic privilege escalation.

SHA-256 in its manifest detects file corruption and archive/manifest mismatches but does not authenticate the publisher. Signed repository metadata, key rotation, dependency solving, service activation and system upgrade policy are outside this prototype.

```sh
python3 native/pkg/dakpkg.py --root ./rootfs list
python3 native/pkg/duckpkg.py --root ./rootfs install hello.tar.gz
python3 native/pkg/duckpkg.py --root ./rootfs verify hello
python3 native/pkg/duckpkg.py --root ./rootfs remove hello 1.0.0
```

The original `duckpkg.py` remains a compatibility implementation entry point. The canonical command is `dakpkg.py`; `DAK_ROOT` selects the root filesystem. `DUCKOS_ROOT` is accepted only as a transitional environment-variable alias.

## Release limitation

SHA-256 protects against accidental corruption and detects payload/manifest mismatches. It does **not** authenticate who published an archive when an attacker can replace both the archive and its manifest. Signed repository metadata, key rotation, dependency solving, version constraints, rollback policy, service activation and atomic system upgrades are not implemented yet. Do not use this prototype as a privileged production package manager.
