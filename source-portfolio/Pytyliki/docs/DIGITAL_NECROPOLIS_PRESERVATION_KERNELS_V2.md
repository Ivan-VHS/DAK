# Digital Necropolis — Pytyliki Integrity and Infrastructure Kernels v2.0

**Status:** proposed native-support profile · **Date:** 2026-12-05  
**Authority:** Kaskad [Digital Necropolis v2](https://github.com/Ivan-VHS/Kaskad/blob/feat/life-continuity-observatory-v1/docs/DIGITAL_NECROPOLIS_POST_MORTEM_INTEGRATION_V2.md).

## Purpose

Pytyliki provides bounded, deterministic native support for archival integrity and infrastructure telemetry. It does not create consciousness, infer identity, decide consent or grant agent privileges. Reaper owns policy; DAK owns archive service composition and MORA; Kaskad owns research claims.

## Proposed native components

| Component | Function |
|---|---|
| Archive hash verifier | Calculate/verify approved content digests and report mismatches |
| Manifest validator | Validate versioned archive metadata and object references |
| Fixity scheduler core | Evaluate due/overdue integrity checks over supplied schedules; no autonomous destructive action |
| Replica comparator | Compare declared copies, hashes, versions and locations |
| Migration verifier | Verify source-to-target object equivalence and preserve lineage |
| Restore-test metrics | Measure restore duration, completeness, error count and resource use |
| Facility metrics | Bound and normalize supplied temperature, power, fan, humidity and link-health samples |
| Robot telemetry parser | Validate robot status, task lease, localization quality and event provenance |

## Integrity rules

- Hash algorithms and versions are identified in each manifest; no silent algorithm substitution.
- A digest match proves byte-level identity relative to the selected digest, not authorship, truth, rights or identity.
- A digest mismatch places the object in a quarantine/review state; it is never silently overwritten with a replica.
- Archive copies must be compared by object version and manifest lineage.
- A fixity check cannot replace a recovery exercise: restore testing verifies that content can actually be reconstructed and used.
- Numeric results carry units, source IDs, time basis, calibration and uncertainty where relevant.

## Storage-media model

The program must not designate any single medium as permanent. SSD, HDD, magnetic tape and optical media have different failure and retention characteristics. The native layer can measure storage health and verify copies, but it cannot predict centuries of retention from one successful test. Planned migrations require a target manifest, checksums before/after, byte counts and an audit record.

## Facility and energy metrics

The module accepts explicit telemetry for rack inlet/outlet temperature, humidity, power, cooling loop status, fan/pump state and alarms. It reports limits and anomalies; it does not command cooling equipment or power systems. Comparisons must normalize units, load conditions, ambient climate and sampling windows.

## Robotics telemetry

The parser records device identity, firmware version, current task, zone authorization, emergency-stop state, battery, localization confidence and sensor faults. A "healthy" status must not be inferred from missing telemetry. Native kernels do not issue motion commands.

## Resource and verification requirements

- Bounded manifest size, record count, path depth and hash workload.
- Checked arithmetic for object lengths, offsets, quotas and time calculations.
- Deterministic output and canonical ordering.
- Negative tests for malformed metadata, digest mismatch, duplicate object IDs, stale replica, corrupted migration and overflow.
- Property/reference tests for hash-stream chunk boundaries and interrupted reads.
- Fault-injection tests for restore failures and partial replica availability.

## Non-goals

No brain scanning, neural emulation, clinical data inference, digital-person identity classification, root credential handling, agent orchestration, device actuation or autonomous deletion logic is implemented in Pytyliki.
