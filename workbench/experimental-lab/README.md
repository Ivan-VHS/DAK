# SAMBU — Experimental Lab

**Historical state:** Experimental Alpha  
**Current home:** `Ivan-VHS/DAK/workbench/experimental-lab/`  
**Role:** internal recovery and integration workbench for the SAMBU-era project family  
**Repository identity:** SAMBU is not a separate repository in the current federation. The merged DAK governance decision in [PR #77](https://github.com/Ivan-VHS/DAK/pull/77) explicitly records it as an internal workstream, distinct from SAM.

## Why this directory exists

The surviving project history identifies SAMBU as an experimental workbench. Its old source tree is not present in the accessible DAK branch, and no independent SAMBU repository is part of the current Ivan-VHS ten-repository portfolio. This directory therefore restores the canonical home and operating contract for the workbench; it does **not** claim to be a byte-for-byte clone of unavailable historical source.

The recoverable work is catalogued in:

- [Legacy recovery map](../../docs/LEGACY_WORK_RECOVERY_AND_INTEGRATION_V1.md)
- [Machine-readable 39-work-item register](../../ecosystem/legacy-work-register.v1.json)
- [Continuous ecosystem integration doctrine](../../docs/CONTINUOUS_ECOSYSTEM_INTEGRATION.md)
- [Machine-readable SAMBU workbench manifest](manifest.v1.json)

## Responsibilities

SAMBU coordinates recovery; it does not become a new owner of every subsystem.

| Legacy line | Canonical owner | Current responsibility |
|---|---|---|
| NUN, NUNLauncher, BlopScore host surface, Potreby, Mora apps and wardrobe | DAK | OS-specific integration, boot/kernel, native services, desktop and applications |
| ReaperCripple and R7–R14 | Reaper | Language, compiler, runtime, IDE, diagnostics and policy language |
| ToolNG, Kloz, selected SaintSI tools | Pytyliki | Bounded C11 host diagnostics and utilities |
| O7–O14 inspection concepts | OPlague | Read-only device, package and driver evidence |
| CineForge, Jungelist-Massive, V7–V14, audio plug-ins | VentuSample | Exclusive audio, DSP, sampling, stems and plug-in ownership |
| Merge queue and MoonTreach | SAM | Merge-policy evaluation, eligibility, queue planning and audit |
| Research and proof corpus | Kaskad | Mathematical claims, proofs, counterexamples and computational evidence |
| Archive, YNI and .ynq | Ynifed | Typed archive, data-language and federation contracts |
| RIFT and context records | MEMENTO | Local-first tasks, context, persistence and recovery |
| KUNGEN methodology and visual identity | Kungen | Karate curriculum, teaching materials and KUNGEN-specific design |

## Admission rules

1. Recover source, requirements, license and provenance before cloning.
2. Assign every capability to exactly one canonical owner.
3. Keep original project history and licenses intact; integrate through versioned adapters where needed.
4. Distinguish `implemented`, `partial`, `planned`, `blocked` and `unresolved`; a catalogue row is not implementation evidence.
5. Require source, tests, supported-target CI and a bounded operational contract before promoting maturity.
6. Keep host tools read-only by default; privileged or destructive work requires an explicit reviewed capability.
7. Do not duplicate audio/DSP outside VentuSample, merge policy outside SAM, or language/compiler ownership outside Reaper.

## Current status

- The workbench identity, canonical path and ownership map are restored in this branch.
- The 39-item register links the current source crosswalks and specialist adoption PRs.
- Pytyliki #665 contains the first accepted/partial implementation from the utility recovery list: `hex-diff`; 95 catalogue entries remain unverified candidates.
- VentuSample #500 carries the C11 signal-analysis / numeric genre-profile source port and its detailed specifications.
- The old SAMBU implementation itself remains an unresolved source-recovery item; no unavailable source is represented as cloned.
- No source migration is considered verified until the exact owning PR's build/test workflows finish and the PR is reviewed/merged.

## Next execution gates

- Recover any surviving SAMBU source archive or historical repository export and compare it against the 39-item register.
- Reconcile each recovered component with the current owner repository before importing.
- Implement the next bounded utility and specialist slices in their canonical repositories.
- Add DAK adapters only where an actual OS/app integration edge exists.
- Keep the default branch protected and merge only reviewed, passing PRs.
