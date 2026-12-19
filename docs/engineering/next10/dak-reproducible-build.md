# NEXT-10 Forecast — DAK Reproducible Build

**Base:** `main` at `c4151c61760093f71040a6702823329ec35997dc` (verified before repair branch creation, 2026-12-19).
**Working branch:** `chatgpt/agent/dak-reproducible-build-20261219`.
**Outcome:** contract-clean, repeatable DAK native/host build, ISO, BIOS/UEFI QEMU smoke evidence and installer-package verification; then apply the same audit/repair gates to the other nine Ivan-VHS repositories.

## Known / Inferred / Unknown

**Known**
- GitHub access and admin/push rights were confirmed for all ten repositories.
- DAK main has a CTest job with four reported failures; prior release ISO workflow stopped during Mora Node tests before ISO assembly.
- DAK root has canonical Mora browser sources in `ecosystem/mora/`; root `mora/` holds the app catalogue, native shell and hardware pages.
- The repository structure profile documents `.github/pull_request_template.md`, `policy/`, `ecosystem/desktop-demo/`, and the peer/workbench boundaries.
- The package/ISO builder runs host builds and tests before packaging; QEMU smoke is a separate acceptance gate.
- A repair branch exists and is based on the verified main SHA above.

**Inferred**
- Several current CI failures are caused by stale test/registry paths following directory moves and by tests whose fixtures no longer match documented API semantics.
- Windows failures include line-ending/filter mismatch and unescaped backslashes in a path embedded in a Reaper literal.
- The release pipeline itself should remain intact if its inputs, paths and test contracts are corrected.

**Unknown**
- Whether the cron and AUR failures still reproduce on the current HEAD (the visible logs may belong to a different source revision).
- Whether native-lowering heap corruption is deterministic and what underlying allocator/UB defect causes it.
- Whether all required peer submodules, toolchain inputs and OVMF firmware remain downloadable/available in this run.
- Whether GitHub-hosted runners will finish every release check before the execution window closes.
- Whether the current installer packages can be safely validated in a disposable environment without host mutation.

## Rolling forecast

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Establish baseline, task manifest and plan | Verify base ref, workflows, AGENTS, doctrine and exact run heads | Run IDs may have stale SHAs; fetch run metadata and compare | High | Ready |
| 2 | Repair canonical layout/taxonomy contracts | Node validator tests and actual tree paths agree | Some logical roots may not be directories; use profile rather than guessing | High | Predicted |
| 3 | Repair traceability and contradictory C test fixtures | Traceability tests plus native CTest | A failed assertion may be stale; retain only exact evidenced changes | High | Predicted |
| 4 | Repair Mora web-shell test roots | Mora tests use extant canonical resources; full npm test | Some tests intentionally target native Mora or separate workbench pages | High | Predicted |
| 5 | Repair Windows Reaper host test failures | Windows CI CTest and Python tests | Heap corruption may be independent; isolate and report separately | Medium | Predicted |
| 6 | Resolve any still-current cron/AUR/native CTest defect | Fresh exact SHA logs and regression RED→GREEN | If old run is stale or no reproducer, do not alter source | Medium | Predicted |
| 7 | Verify pinned peer inputs and all host workbench builds | Submodule SHAs/licenses, per-project build and test results | Submodule URL or pin drift blocks release; no floating peer updates | Medium | Predicted |
| 8 | Generate a reproducible DAK ISO | Clean build with locked inputs; ISO checksum and manifest | Missing ISO/firmware tools: record exact blocker; never fabricate outputs | Medium | Predicted |
| 9 | Verify BIOS/UEFI boot and installer payloads | QEMU markers, checksums, package manifest/SBOM tests | UEFI firmware or QEMU unavailable; report unverified paths | Medium | Predicted |
| 10 | Run equivalent evidence/repair pass for remaining nine repos | Per-repo green build gates or written blockers; draft PRs | Large cross-repo scope; prioritize build/release-critical P0/P1 and split isolated PRs | Medium | Predicted |

## Execution ledger

- Baseline source: main SHA recorded above; exact current main and branch refs must be rechecked before the first edit.
- Prior observed failures: DAK Node/Mora path tests, repository layout registry, software taxonomy source path, allocator traceability symbols, game-input status expectation, scheduler deadline fixture, Windows Reaper patch/FFI tests and native-system operation count.
- No release, deploy, secret edit, or merge is authorized by this task branch.
