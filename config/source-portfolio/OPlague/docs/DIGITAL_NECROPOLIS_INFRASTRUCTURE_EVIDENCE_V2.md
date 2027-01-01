# Digital Necropolis — OPlague Infrastructure Evidence Profile v2.0

**Status:** proposed read-only inspection profile · **Date:** 2026-12-05  
**Authority:** Kaskad [Digital Necropolis v2](https://github.com/Ivan-VHS/Kaskad/blob/feat/life-continuity-observatory-v1/docs/DIGITAL_NECROPOLIS_POST_MORTEM_INTEGRATION_V2.md).

## Purpose

OPlague may contribute read-only hardware and software-package evidence for Digital Necropolis facilities: storage devices, network adapters, optical transceivers, environmental controllers, rack sensors, power-monitoring modules and facility robots.

This is an extension of the existing device/driver inspection workbench. It is not a data-centre management controller, storage repair utility or robot command system.

## Evidence categories

| Category | Inventory evidence |
|---|---|
| Storage | device model, firmware/package metadata, interface, reported capacity, health data source and OS status |
| Network | NIC identity, bus/interface, supported link modalities, transceiver/vendor metadata and reported status |
| Fiber/active cables | transceiver or active-cable IDs, supported standard claims, diagnostics source and link status |
| Environment | temperature, humidity, pressure and airflow sensor inventory with ranges and calibration claims |
| Power | UPS/PDU identity, firmware metadata, advertised telemetry and OS/network accessibility |
| Robotics | controller identity, firmware hash/version, sensor modules, interface and package provenance |
| Facility controls | static inspection of signed manifests and configuration artifacts supplied for review |

A vendor specification is not proof of calibration, operational fitness or standards compliance. A device-driver match remains a candidate for human review, not a compatibility certificate.

## Read-only and trust boundaries

- Do not install, update, flash, configure, start or stop any hardware.
- Do not execute firmware, drivers, scripts, installers or packages.
- Do not issue movement, connector-cleaning, power-switching or cooling commands.
- Treat USB descriptors, archives, manifests and vendor metadata as untrusted.
- Preserve size, path, decompression and parser budgets.
- Device identity, measured telemetry and operator-supplied labels remain distinct evidence classes.
- Do not ingest archive-owner personal data or post-mortem content through hardware inventory.

## Information-board contribution

OPlague can provide an auditable device-readiness panel: detected hardware, firmware evidence, advertised capabilities, unknowns, stale inventory and review flags. A server, cable or robot is not operational merely because its driver is present.

## Verification plan

Add bounded fixtures for malformed descriptors, conflicting device identities, transceiver range mismatches, unsupported firmware formats, stale telemetry and forged vendor strings. Verify that all new inspection paths remain side-effect-free and existing package inspection boundaries do not regress.
