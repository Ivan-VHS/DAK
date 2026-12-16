# DAK package components

This directory now contains two separate package mechanisms with different trust and installation scopes.

## `dak-app` — IVHS user-space application broker

`dak/packages/app_install.py` and the C11 `dak_app_install_policy` library implement the DAK host-side IVHS application-install contract. It uses per-user application data, GitHub artifact provenance verification, exact user approval, bounded archive extraction, immutable versions, registry verification and rollback.

Build the C11 admission policy with the repository's top-level CMake build. The Python broker refuses installation when the native policy library cannot be loaded.

See [IVHS application installation on DAK](../../docs/IVHS_APP_INSTALLER_V1.md).

## `duckpkg.py` — legacy rootfs package-store prototype

`duckpkg.py` remains a dependency-free package-store prototype for isolated DAK rootfs experiments. It writes into a caller-supplied `--root`; it is not the IVHS host application installer, does not authenticate publishers, and must not be used as a privileged production package manager.

SHA-256 in its manifest detects file corruption and archive/manifest mismatches but does not authenticate the publisher. Signed repository metadata, key rotation, dependency solving, service activation and system upgrade policy are outside this prototype.

Keep AUR system-image A/B updates, `dak-app` user-space applications and the legacy rootfs prototype separate.
