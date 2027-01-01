# Pytyliki System Suite 563 for Duck

This integration consumes the canonical Pytyliki catalogue and stages the
native command plus its versioned catalogue into a selected Duck rootfs.

## Maturity baseline

- 563 stable catalogue entries across 12 categories.
- 17 native C11 handlers are compiled into pytyliki-duck-system.
- 17 entries point to existing DAK dak-tools commands. They remain owned by
  DAK and are not launched by the Pytyliki CLI.
- 529 entries are specifications only, not runnable binaries.

The 15-app Mora system-application catalogue is a separate contract and is
not replaced or expanded by this command-line tool registry.

## Build and stage

    python tools/validate_pytyliki_system_suite.py --source ../Pytyliki/duck-system-suite/catalog.v1.json
    python tools/pytyliki-system-suite/install.py --source ../Pytyliki --prefix build/duck-rootfs/usr

The installer uses argv-based subprocess calls without a shell, builds the
native target, runs its CTest checks, and stages the executable and catalogue.

## Runtime ownership and safety

DAK must enforce capabilities before calling the native CLI. Default authority
is deny. File content reads and process metadata reads use separate grants.
Delegated commands must pass through the existing DAK command broker. The CLI
is not itself a privilege boundary.

No program receives implicit permission to write MMIO, DMA, firmware, drivers,
power settings, kernel state or system services.
