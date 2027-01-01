# Environmental sensor evidence profile for OPlague

**Status:** architecture proposal · **Version:** 1.0.0 · **Date:** 2026-12-04  
**Scope:** read-only hardware/package inspection and evidence capture.

## Purpose

OPlague can extend its device-and-driver evidence workbench to inventory environmental instrumentation used by the Life Continuity Observatory (LCO): temperature and humidity sensors, pressure sensors, water-analysis instruments, low-light/thermal devices, data loggers and gateway controllers.

This is an **inspection profile**, not a sensor-management suite. It does not configure, install, flash, calibrate, start or stop a device. The existing read-only and bounded inspection boundary remains authoritative.

## Placement in the existing pipeline

The profile fits the current flow:

device inventory → bounded package inspection → hardware-ID candidate matching → evidence report → explicit export

The domain adapter adds typed sensor descriptors and capability evidence to inventory/report stages. It does not turn a hardware-ID match into a compatibility certificate.

## Sensor descriptor

A descriptor may contain stable local device reference and hardware identifiers; reported manufacturer/model strings; bus and interface class; advertised measurement modalities and ranges; firmware/package version and package hash; signing/provenance metadata where available; OS-reported status and last-observed time; capability evidence source and limitations.

An absent capability is unknown, not false. A declared range is vendor metadata, not a calibration certificate. A driver match is a candidate for manual review, not permission to install.

## LCO evidence adapters

| Adapter | Read-only responsibility |
|---|---|
| Temperature/thermal | Describe sensor identity, range and telemetry-source metadata |
| Water instrumentation | Inventory pH, conductivity, turbidity, dissolved-oxygen and laboratory-interface devices |
| Low-light/IR | Distinguish visible, infrared and other sensor modalities |
| Environmental gateway | Inspect protocol descriptors and package metadata without connecting to untrusted services |
| Cryogenic-storage monitor | Record device identity and stated sensor capabilities; no valve, pump, heater or cryogen control |

The output uses a versioned evidence envelope compatible with DAK's LCO observation contract. Sensor observations retain event time, unit, uncertainty, calibration state and provenance. OPlague does not fabricate missing measurements.

## Facility evidence snapshot binding

The reusable facility inventory envelope is [OPlague Facility Evidence Snapshot v1](../schemas/oplage.facility-snapshot.v1.schema.json). It records device identity, reported modalities/ranges, firmware/package evidence, last observation time and inspection findings. It deliberately contains no measurement time series. Sensor measurements belong to the Pytyliki native observation frame and DAK LCO Observation v1; OPlague contributes read-only device/capability evidence only.

## Security and privacy

- Preserve archive-entry, file-size, path and decompression budgets.
- Never execute inspected firmware, DLLs, drivers, scripts or package installers.
- Never install, update, flash or configure hardware.
- Treat USB descriptors, INF/UDRV metadata and vendor strings as untrusted input.
- Do not collect human identity or medical records as part of hardware inventory.
- Keep telemetry content outside package-inspection reports unless explicitly supplied and validated under a separate schema.

## Information-board contribution

OPlague contributes the device-readiness panel: detected devices, supported modalities, firmware/package evidence, unknown capabilities, stale inventory and manual-review flags. It does not present a sensor as operational solely because a compatible driver candidate exists.

## Verification plan

Add fixtures for valid and malformed sensor descriptors, unknown modalities, contradictory ranges, duplicate hardware IDs, untrusted package metadata and oversized archives. Confirm inspection remains side-effect-free and existing INF/ZIP/PE/UDRV safety tests remain unchanged.

No device-control or clinical functionality is implied until a separate security review, domain schema and implementation proposal are accepted.

## Crystalline Pact sensor-evidence profile

The parent concept and its epistemic statuses are maintained in [Kaskad — Crystalline Pact Alpha-Genesis v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md).

OPlague may add read-only evidence descriptors for:
- visible/low-light cameras and their minimum illumination claims;
- infrared/thermal imagers with spectral band, detector class and temperature calibration metadata;
- Raman/IR/UV-visible spectrometers with instrument range and calibration provenance;
- temperature, pressure, humidity and thermal-gradient loggers;
- water-analysis devices for pH, conductivity, turbidity and dissolved-gas measurements.

Vendor specifications are not calibration certificates. A device inventory or driver match does not prove an SASV result, floral resonance or True Ice. OPlague reports the identity and evidence of the instrumentation only; the measurement and scientific interpretation remain separate records.

No device may be configured, calibrated, flashed, installed or actuated by this profile. All firmware and package content remains untrusted and subject to existing bounded static inspection.
