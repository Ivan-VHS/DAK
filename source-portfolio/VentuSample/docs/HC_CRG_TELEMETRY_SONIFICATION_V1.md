# HC-CRG Offline Telemetry Sonification v1

**Owner:** VentuSample  
**Status:** declarative render profile and synthetic example; no clinical or facility controller  
**Schema:** [hc-crg-telemetry-sonification.v1.schema.json](../schemas/hc-crg-telemetry-sonification.v1.schema.json)

## Why this belongs in VentuSample

VentuSample is an offline audio/DSP workstation. Its narrow role in HC-CRG is to offer an optional, reproducible auditory representation of non-personal facility telemetry for an operator reviewing trends. This is a presentation format, not a medical sensor, warning system or safety instrument.

The input is the Pytyliki HC-CRG facility telemetry envelope. Only allowlisted non-personal metrics are accepted. A rendering profile declares its mapping ranges, output frequency bounds, amplitude, seed, sample rate and maximum duration. It never reads a microphone, monitors a live input, connects to a facility, or triggers a process.

## Offline-only contract

- Rendering occurs only after an explicit local user action.
- Output is a bounded PCM16 WAV file.
- No real-time callback, plugin dispatch, DAW transport, network upload or background telemetry collection is involved.
- Mapping parameters are a human-selected visualisation convention, not biological or equipment thresholds.
- The same input, profile and seed should produce the same render under the same supported build.
- Missing, stale, invalid or uncalibrated inputs must remain visibly annotated or silent; do not sonify unknown as a normal numeric measurement.

## Safety semantics

The schema fixes clinical_use, diagnostic_use, safety_alarm, real_time_output and automatic_action to false. human_review_required is true. The output must not be used as an alarm, diagnosis, medical decision, cryogenic controller, pump command, valve command or recovery trigger.

The synthetic example shows how a facility operator could map two already-collected signals to a bounded offline sound. Its numbers are illustrative interface settings, not recommended operating thresholds.

## Relationship to existing CLife pod

The existing [CLife Immortality Pod](CLIFE_IMMORTALITY_POD.md) is an offline project-state snapshot/recovery adapter. It preserves application bytes and does not preserve human beings or biological material. HC-CRG sonification is a separate audio-presentation extension and does not change CLife.

## Verification boundary

This PR adds a JSON Schema, declarative profile and documentation. It does not add executable DSP logic, claim biological inference or certify an audio warning workflow. Any future renderer must be integrated through the existing offline engine, carry provenance and include deterministic golden-output tests before being marked implemented.
