# Controlled Implosion Standard v1

**Status:** repository-level engineering method; documentation and review policy only. This change does not alter executable behavior.

## 1. Meaning and scope

In physics, *implosion* describes an inward collapse under a pressure difference or converging force. The term has also been used in phonetics for implosive consonants, and metaphorically for organizations whose internal processes contribute materially to their own collapse. These are distinct meanings, not one universal mechanism.

For Pytyliki, **controlled implosion** is an explicitly defined engineering analogy: converge overlapping diagnostic and measurement surfaces into the smallest coherent, bounded, reproducible pipeline while preserving evidence, caller-owned boundaries and recovery. It is not a claim that software undergoes a physical implosion, nor a synonym for deleting code.

## 2. Operating rule

The target shape is:

`host facts → bounded workload → checked result → versioned evidence envelope`

The minimum coherent core consists of:
- read-only host profiling;
- bounded CPU, memory and numerical measurements;
- explicit run configuration and repeat settings;
- checksums/statistics and the `pytyliki.report.v1` evidence envelope;
- tests proving input bounds and stable interpretation.

The Workbench remains a focused adapter over supported native APIs. Historical interfaces are not promoted into the supported release path merely to make the repository look smaller. The retained legacy CLI and the excluded historical GUI remain isolated until a separate reconciliation proves compatibility.

## 3. Invariants that must survive convergence

1. Host inspection remains read-only: no register, clock, voltage, firmware, device, affinity or scheduling mutation.
2. Measurement limits remain explicit and enforced before work begins.
3. Results remain tied to host facts, build, workload and run configuration.
4. An ISA report is capability evidence, not proof that an instruction was executed.
5. Fake MCU/MMIO/DMA models remain visibly test-only.
6. Public CLI output, report fields and ABI are not silently changed during structural cleanup.

## 4. Application procedure

1. Inventory each CLI, Workbench, library and report entry point.
2. Record its owner, supported status, inputs, outputs and tests.
3. Identify duplicate presentation or orchestration without assuming that similar names mean identical behavior.
4. Select one canonical measurement path; keep hardware adapters and historical compatibility paths outside it.
5. Move one boundary at a time, preserving adapters where users or tests depend on them.
6. Compare before/after report envelopes and repeatability evidence.
7. Retire a path only after parity, deprecation notice and a tested fallback.

## 5. Acceptance evidence

A convergence change is acceptable only when the relevant CMake/CTest and CI targets pass; input and workload limits are tested at boundaries; repeated runs retain the documented statistical meaning; report schema compatibility is checked; and the README does not overstate hardware access or benchmark conclusions.

Track baseline and resulting counts for duplicate entry points, duplicated logic, dependency edges and configuration knobs, but do not optimize any one count in isolation. A smaller codebase that weakens evidence or increases hidden coupling is a failed implosion.

## 6. Stop conditions

Stop and split the change when a path has no owner, a report loses provenance, a hardware side effect becomes possible, a legacy contract is not understood, a required test is missing, or rollback cannot restore the previous supported behavior.

## 7. Terminology note

The adaptation above is a Pytyliki engineering convention. It must not be confused with the physical meaning of implosion, with an implosive speech sound, or with organizational collapse.

## Sources

- [Etymology and first recorded use](https://www.etymonline.com/word/implosion) — records the 1829 coinage and the original inward-collapse sense.
- [Académie française: implosion](https://www.dictionnaire-academie.fr/article/A9I0413) — distinguishes physical collapse, demolition by analogy, metaphorical extension and phonetics.
- [Bozeman, “Toward a Theory of Organizational Implosion”](https://doi.org/10.1177/0275074010381781) — organizational failure caused in significant part by internal organizational action.
