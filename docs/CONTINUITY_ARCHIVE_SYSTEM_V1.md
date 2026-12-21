# DAK Continuity Archive System v1

**Contract:** `dak.continuity-archive.v1`  
**Status:** user-space service specification and manifest schema; no claim of centuries-long availability or biological preservation capability.

## 1. Boundary

This subsystem preserves digital objects and their ability to be interpreted, verified and restored. It does not operate cryogenic equipment, diagnose people, infer consciousness, make clinical decisions or authorize human-preservation procedures.

DAK's freestanding kernel remains separate from user-space archival services. Reaper owns archive policy and workflow orchestration; Pytyliki owns bounded native storage, memory, hashing and device mechanisms behind explicit capability contracts. Kernel, boot, driver ABI, syscall and on-disk structures are not changed by this proposal.

## 2. Lifecycle

The service model follows an OAIS-like sequence:
1. **Ingest:** identify source, validate format, preserve original bytes and capture rights/provenance.
2. **Package:** create a versioned manifest containing object identity, size, hash, format and dependencies.
3. **Replicate:** write copies across independent failure domains and verify each copy.
4. **Audit:** append events for ingest, validation, replication, fixity, access, restore, migration and withdrawal.
5. **Restore:** reconstruct a working object in a quarantine area, verify hash and dependencies, then record the outcome.
6. **Migrate:** transform formats only through a versioned, logged process retaining original and derived objects.
7. **Review:** periodically assess media obsolescence, key recovery, software dependencies, capacity and restore objectives.

## 3. Integrity and durability

A hash proves byte identity relative to the hashed input; it does not prove that the source was true, complete, safe or scientifically valid. A successful restore drill proves the tested path under the tested conditions, not indefinite survival.

Every object requires:
- stable ID, byte length, format identifier and SHA-256;
- source, rights/consent record and access classification;
- at least one named copy and explicit failure-domain identity;
- last verified timestamp and integrity state;
- immutable or append-only event history;
- retention, withdrawal, deletion and legal-hold policy;
- declared Recovery Point Objective and Recovery Time Objective;
- periodic fixity and full restore tests.

Media diversity (disk, SSD, tape, offline copy, optical or paper) is useful only when failure modes, format readability, storage conditions and restore procedures are tested. Paper, tape and solid-state storage are media layers, not substitutes for a preservation plan.

## 4. Security and identity records

Archives that contain personal or posthumous data require least-privilege access, encryption, key recovery governance, audit logs, access revocation and a documented rights/consent basis. A digital representation is not silently treated as the person. A withdrawal or access restriction must propagate through active copies, replicas, indexes and derived exports according to the declared lawful policy.

## 5. Autonomous maintenance

Maintenance robots or agents may be represented as bounded service principals with identity, task scope, resource budget, allowed actions, human override and fail-safe state. They must not inherit general administrator privileges. A maintenance task emits an auditable event and fails closed on unknown device state.

## 6. Reliability objectives

Each deployment must define its own failure model:
- site loss, power loss, network partition and cooling failure;
- media bit rot and controller failure;
- key loss or compromise;
- software/format obsolescence;
- operator error and malicious modification;
- correlated failure across nominally separate copies.

RPO/RTO, copy count and verification cadence are deployment parameters, not universal guarantees. Qualification requires fault injection and restore drills with recorded recovery results.

## 7. Acceptance gates

A release candidate must pass schema validation, malformed input and path tests, hash mismatch tests, replica divergence tests, audit-chain tampering tests, key-recovery exercises, permission tests, restore drills, migration rollback tests and recovery objective measurements.

This subsystem becomes implemented only when code, tests and recorded run evidence exist. A schema or document alone is specification status.

## 8. Standards alignment

The archive lifecycle is designed for alignment with ISO 14721:2025 (OAIS) and PREMIS 3.0 preservation metadata; metadata should follow FAIR principles where access policy permits. This document does not claim formal ISO certification.

References: [ISO 14721:2025](https://www.iso.org/standard/87471.html), [PREMIS](https://www.loc.gov/standards/premis/), [FAIR Principles](https://doi.org/10.1038/sdata.2016.18).
