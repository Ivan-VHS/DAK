# Native Observation Contracts v1

**Contract:** `pytyliki.observation-frame.v1`  
**Status:** schema and architecture specification; no new device adapter is claimed as implemented.  
**Canonical ownership:** Pytyliki native mechanism layer; Reaper retains domain and admission policy.

## Scope

This contract defines bounded acquisition records for native sensors and host/device inspection. It is suitable as a transport envelope for temperature, pressure, humidity, power, optical, acoustic, storage-health and other instrument readings after a specific adapter has been qualified.

It does not define what a measurement means for a patient, preservation subject or clinical decision. It does not provide a cryogenic controller, medical-device runtime, hardware-write interface, actuator policy or a guarantee of sensor accuracy.

## Frame invariants

Each frame has:
- a stable frame identifier and UTC capture time;
- a declared clock domain, synchronization state and time uncertainty;
- an adapter/device identity and explicit `read_only` mode;
- one or more named quantities with numeric value, UCUM unit, quality state and uncertainty;
- calibration/sample references where applicable;
- buffer ownership, lifetime, alignment and byte-length rules;
- maximum channel count, frame bytes and deadline;
- a SHA-256 integrity record.

A timestamp without a declared clock domain is invalid. Clock synchronization must not be inferred from similar timestamps. When a frame combines devices, the adapter must state how clock offset, drift and uncertainty were obtained.

## Runtime ownership

Pytyliki owns bounded native operations: buffer validation, clock reading, typed conversion, device readout, memory ownership and host supervision. Reaper owns measurement policy, protocol authorization, acceptance thresholds, evidence interpretation and user-facing workflow.

Unknown adapters are denied execution. Inspection is the default. No sensor schema grants permission to write a device, change firmware, open a valve, alter temperature, energize a heater or perform any medical intervention.

## Qualification criteria

A native adapter is not qualified until it passes:
1. schema-positive and schema-negative fixtures;
2. malformed lengths, NaN/infinity, overflow, alignment and bounds checks;
3. timestamp-domain and clock-drift fixtures;
4. calibration-state and missing-value behavior;
5. buffer ownership and lifetime tests, including use-after-release cases;
6. deterministic replay from captured raw frames;
7. fault injection, timeout and device-disconnect tests;
8. native ABI compatibility and platform-specific verification;
9. independent comparison against a traceable reference instrument where accuracy is claimed.

The schema is a transport contract, not a metrology certificate. Calibration traceability and uncertainty budgets remain attached to the instrument and method records owned by the scientific domain in Reaper.

## Language routing

New application policy and interpretation remain Reaper `.rpr`. New bounded native acquisition and memory/clock mechanisms belong in Pytyliki. The existing C11 implementation is bootstrap/compatibility material until the Pytyliki-native path demonstrates parity and meets its retirement gate. Do not add a third general-purpose product language.

## Acceptance states

Every adapter qualification reports `pass`, `fail`, `not_tested` or `not_applicable_with_reason`. Unknown is not pass. A schema-valid frame proves only structural validity, not sensor correctness, scientific validity or clinical suitability.

## Scientific references

The domain-level record contract and epistemic criteria are defined by [Reaper Scientific Continuity Domain v1](https://github.com/Ivan-VHS/Reaper/blob/codex/scientific-continuity-domain-v1/docs/SCIENTIFIC_CONTINUITY_DOMAIN_V1.md). The Reaper contract aligns machine-readable units with UCUM and physical quantities with SI; it does not claim standards certification.
