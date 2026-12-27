# OPlague — Product and First-Release Target

## Product objective

OPlague is a cross-platform device and driver-package evidence workbench. The first release should turn its existing read-only inspection capabilities into a dependable installed application for inventory, offline package analysis, hardware-ID candidate comparison and evidence-case export.

## First-release user journey

1. Install and launch OPlague.
2. View a read-only device inventory on supported Windows systems.
3. Import a user-selected INF/ZIP/UDRV or supported binary/configuration file.
4. Inspect bounded metadata, hashes and candidate hardware-ID relationships.
5. Save or verify an evidence case and export a report.

## Delivery scope

- Desktop workflow around the existing CLI/core, with explicit Windows-only live inventory and portable offline workflows.
- Safe file import, size/path/resource limits, clear untrusted-input warnings and actionable parser errors.
- OPL support matrix tied to parser/runtime tests; no driver loading, installation, mutation or payload execution.
- Installer/package, version provenance, logs, report export, clean install and sample-file smoke tests.

## Release gate

Test valid and malformed packages, path traversal and oversized inputs, cancellation, report reproducibility, Windows live inventory and Linux/macOS offline workflows. Hardware-ID matches remain candidates—not compatibility certification.

## Definition of first release

A user can install OPlague and produce a reviewable, source-attributed device/package audit without changing the machine.