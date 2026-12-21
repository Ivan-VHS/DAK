# Arcade1B DX — ecosystem adapter map

This document records the verified integration seams in the reachable repositories. It distinguishes **implemented in this pull request**, **existing upstream capability**, and **not yet wired**. An existing workflow is not evidence that a DX adapter is already connected.

| Repository | Existing verified seam | DX adapter contract | Status in this change |
|---|---|---|---|
| DAK / Duck | .github/workflows/dak-game-engine.yml, C17 game-engine core, root CMake | Native C11 DX state machine, Pack=4 ABI, deterministic snapshot and .NET 9 contract host | Core added on branch in PR #662. Potreby stays separate and remains the Ivan/Mora game. |
| OPlague | .github/workflows/native-polyglot-conformance.yml, .github/workflows/federation.yml, tools/federation.py, tools/pytyliki_ffi.py, device-snapshot schema | Import RunReport and replay digests as versioned evidence; verify repository/task identity and source commit before federation | Adapter point audited; DX ingestion is not yet wired. |
| Pytyliki | .github/workflows/abi-conformance-v1.yml, .github/workflows/platform-adapters.yml, ABI layout manifests and processor evidence | Publish host CPU/ABI profile and P95/P99 measurements as host diagnostics; these values must not enter deterministic frame state | Existing capability audited; no DX-specific report producer added. |
| Reaper | .github/workflows/native-c17-evidence.yml, .github/workflows/processor-engineering.yml, C17 AOT and Pytyliki host evidence path | Compare Reaper reference-runtime output with the native core using fixed Seed and recorded FrameInput, then report first divergent tick/hash | Existing seam audited; replay interpreter adapter is not yet wired. |
| Kaskad | docs/DAK_FORMAL_CONTRACTS.md, .github/workflows/native-language-boundary.yml | Store invariants, evidence references, hash-convergence reports and release-gate provenance; keep native implementation out of Kaskad | Spec/evidence seam audited; no native source added, preserving its language boundary. |
| Ynifed | .github/workflows/native-c11-hardening.yml, C11/C17 GCC/Clang/MSVC matrix, CLI and native contracts | Consume the same report identity and hash fields through a strict native CLI adapter | Build/CLI seam audited; DX command adapter is not yet wired. |
| SAM | .github/workflows/polyglot-contracts.yml, contracts/merge_gate.v1.json | Require author/task, report schema, content hash and green CI evidence before federation or release gates | Gate contract audited; RunReport importer is not yet wired. |
| Kungen / KUNGEN KARATE-DŌ | .github/workflows/validate-docs.yml, strict handbook navigation and documentation validation | Validate fighter/arena SVG assets, brand tokens, image manifest references and tutorial navigation before packaging | Documentation/asset validation seam audited; DX asset manifest has not been connected. |

## Integration rules

1. **Simulation boundary:** only the C11 state machine owns gameplay state. Host telemetry, CPU profiling, audio capture, renderer timing, wall-clock time and repository metadata are diagnostics or presentation inputs and must not mutate a replayed frame.
2. **Evidence identity:** every exported report includes author and task identity. A report should additionally carry schema version, source commit, seed, final tick, CRC32 and XXHash64 before an adapter accepts it.
3. **Compatibility:** consumers negotiate the DAK_ARCADE1B_ABI_MAJOR/MINOR pair. Unknown major versions fail closed; additive minor versions preserve the existing field order and Pack=4 layout.
4. **Replay parity:** a consumer compares per-tick digests and reports the first divergent tick, not just the final score. Hardware profiles can annotate the run but cannot change the deterministic result.
5. **No implied integration:** a workflow or adapter path listed above is an existing verified capability, not a claim that the DX integration is already present in that repository.

## Work intentionally outside PR #662

- A complete native multiplayer transport and rollback prediction/confirmation protocol.
- Production fighter/arena renderer, 320×240 and 256×224 host selection, animation atlases, VFX, audio, input calibration and launcher screens.
- arcade1b:// protocol registration and package/release installation on Windows, Linux and macOS.
- saves.json version migration and production save-game storage. This PR adds atomic RunReport writing, not the complete save system.
- DX-specific adapter commits in OPlague, Pytyliki, Reaper, Kaskad, Ynifed, SAM and Kungen.
- Repositories under the separate bboroski account: they were not returned by the connected GitHub account during this audit, so no source changes were attempted there.
