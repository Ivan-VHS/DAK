# Potreby ecosystem calibration

**Calibration snapshot:** 25 December 2026  
**Target:** Ivan-VHS/Potreby  
**Active product:** one native C++20/X11 tactical fighting game, 60 Hz simulation  
**Current release qualification:** Linux x86_64 only

This document records the neighbouring repositories reviewed, which of their modules and engineering practices are relevant to Potreby, and which capabilities must remain outside the game. The machine-readable source of truth is `ecosystem-calibration.v1.json`; validate it with `python tools/validate_ecosystem_calibration.py`.

## Integration rule

Potreby consumes contracts, test methods and narrowly scoped adapters—not whole repositories. A module is not integrated merely because its source exists elsewhere. Every cross-repository dependency needs an owner, a versioned interface, an explicit permission boundary and a Potreby-side acceptance test. A green workflow in another repository is evidence for that repository only.

## Reviewed repository map

| Repository | Reviewed modules and capabilities | Safe Potreby use | Boundary |
|---|---|---|---|
| **Reaper** | Python reference lexer/parser/runtime; Canonical IR and bytecode VM; versioned `.rpr` module loading; bounded resource ledger; C17 compiler/runtime smoke; processor-control and federation contracts | Canonical source contracts for deterministic simulation/data; pinned reference-runtime acceptance tests | Does not replace the native host. Native compiler parity is not assumed. Privileged processor, cloud and unrelated compiler services stay out of the game binary. |
| **DAK** | C11/C17 native game engine; game-engine host tests; Potreby visual-standard policy; Reaper policy checks; Mora semantic theme contract; DAK application/runtime integration | External game/visual conformance references when a Potreby DAK adapter changes | DAK kernel, boot, device, network-driver and privileged OS services are not game dependencies. Linux/X11 is not DAK desktop certification. |
| **Pytyliki** | Read-only CPU/memory/usable-ISA inventory; bounded benchmark suite; C11 arenas/pools; metrics API; caller-buffer C ABI v1; static source diagnostics; processor-fabric resource evidence | Build-time diagnostics, bounded measurement and reproducible performance evidence | No host CPU changes, affinity writes, privileged operations or hardware control. No runtime dependency without a demonstrated need. |
| **OPlague** | Bounded ZIP/path/size/compression inspection; manifest and payload SHA-256 checks; deterministic report fingerprints; dry-run/read-only admission; Rust workspace with unsafe code denied | Release archive inspection, path/type/size rejection, digest manifests and source/artifact provenance | Windows PnP and driver-store functions do not belong in the fighting game. Package metadata is not trusted without checking bytes. |
| **VentuSample** | Seeded audio generation; bounded WAV import/export; offline DSP/effect chains; pack manifests; deterministic render metadata; Qt audio workflow | Preserve audio-source provenance outside the game and keep ownership clear | Audio production belongs to VentuSample. No DSP rack, DAW/synth modules or WAV/MP3 payloads enter Potreby releases without a separate rights and runtime decision. |
| **Kaskad** | Typed mathematical domains/codomains; assumptions and preconditions; invariants/termination; boundary cases/counterexamples; proof dependencies and provenance; distinct proof/review/computational status | Calibrate combat/data contracts, replay invariants, boundary tests and evidence wording | Kaskad is documentation/research-first and claims no runtime. A simulation or passing test is not a proof or balance certification. |
| **SAM** | Ecosystem verification/audit targets; multi-language test orchestration; reusable suite-bundle workflow; artifact-first release publication; pinned Reaper reference dependency | Order checks as build → test → package → inspect → publish; preserve exact source and artifact provenance | Unrelated SAM services, databases, orchestrators and language runtimes do not enter the game package. External suite success is not Potreby evidence. |
| **Kungen** | Governance metadata validation; catalogue consistency checks; unit-tested documentation tools; strict MkDocs navigation/link build | Keep release checklist and project claims validated and evidence-scoped | Kungen handbook tooling and sports-specific content are not game dependencies. Documentation correctness does not imply runtime correctness. |

Exact main-branch source revisions reviewed for this calibration are recorded in `ecosystem-calibration.v1.json`. These are dated inspection snapshots, not promises that the repositories remain unchanged.

## Calibration decisions

1. **One product, one host.** The default game target remains the native C++20/X11 executable. The deterministic 60 Hz contract stays explicit; research tools and reference libraries are not presented as second games.
2. **Reaper remains a reference contract.** Potreby `.rpr` tests run against an explicitly pinned Reaper runtime. The reference runtime is not described as native host integration.
3. **DAK remains an external integration boundary.** DAK game and visual contracts are applicable, but they are tested in their owning source/runtime rather than silently flattened into the Potreby package.
4. **Build integrity is fail-closed.** Release packaging verifies archive member paths, types, sizes, executable bit, ELF64 little-endian x86_64 identity, staged-binary equivalence and SHA-256 digests.
5. **Media provenance is conservative.** Unverified artwork and audio stay outside the portable package. An asset manifest is not redistribution permission.
6. **No audio-production runtime.** The game remains separate from VentuSample; audio-production modules stay disabled.
7. **Evidence is revision-scoped.** A test report identifies its source SHA, target platform and tested artifact. DAK/Windows/macOS, online PvP, rollback or final-art claims need separate evidence.
8. **Calibration is testable.** The validator checks repository coverage, pinned revision syntax, ownership, approved uses and forbidden transfers in CI.

## Current qualification boundary

The current portable release target is Linux x86_64 with an X11 display for interactive play. CLI help, version and self-test must run without a display; the release workflow additionally checks an X11 window under Xvfb. Windows/macOS builds, DAK desktop certification, online PvP, rollback netcode, production sprite animation and bundled archival media are not claimed by this calibration.
