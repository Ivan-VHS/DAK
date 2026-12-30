# Facility Evidence Inspection v1

**Contract:** `oplage.facility-snapshot.v1`  
**Status:** read-only inspection schema and design; no new device adapter or live facility integration is claimed.

## Purpose

OPlague may inspect evidence produced by storage, power, UPS, cooling, environmental and network equipment in a preservation or archival facility. It collects inventory, telemetry and fault status for human review.

This extends the existing device/package evidence workbench without changing its safety boundary: OPlague remains read-only. It does not install, remove, load, unload, patch or execute drivers; it does not reconfigure hardware, control temperature, operate valves, or certify medical or cryogenic suitability.

## Data model

A snapshot contains:
- capture time and read-only provider identity;
- pseudonymous facility and asset IDs;
- equipment category, model and firmware metadata;
- readings with quantity identifier, numeric value, UCUM unit, time and quality;
- optional calibration references and uncertainty;
- alerts with severity, stable code and message;
- a deterministic snapshot integrity hash.

A schema-valid snapshot is not proof that a device is correctly calibrated or that a facility is safe. Unknown telemetry remains unknown. An unavailable sensor must not be replaced with zero or a guessed value.

## Language and backend routing

Reaper owns inspection policy, alert interpretation, operator workflow and evidence retention. Pytyliki owns bounded native read-only inventory and acquisition adapters. OPlague's existing package inspection and compatibility analysis remain evidence-only. Unverified language adapters remain inspect-only.

## Qualification gates

- malformed, oversized, duplicate and inconsistent asset records;
- invalid units, NaN/infinite values, missing timestamps and stale readings;
- source identity and snapshot-hash verification;
- device disconnect, partial inventory and unavailable telemetry;
- deterministic replays from recorded fixtures;
- confirmation that all code paths remain read-only;
- platform-specific tests against supported inventory providers.

No facility control path is introduced by this schema. Any future actuation product would require a separate safety case, authorization model, independent review and explicit project scope; it must not be smuggled into OPlague inspection.
