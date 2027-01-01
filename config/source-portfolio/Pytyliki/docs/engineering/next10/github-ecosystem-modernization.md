# NEXT-10: GitHub ecosystem modernization

**Task:** evidence-led CI and repository baseline, beginning with the confirmed Pytyliki structure gate mismatch.  
**Updated:** 2026-12-13  
**State:** implementation in progress.

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inventory connected repositories, default branches, README blobs, open PR lower bounds, and representative PR CI results | GitHub account response and run IDs; record exact SHAs and sources | PR search caps results at 100 per repository; report lower bounds | High | Verified |
| 2 | Correct Pytyliki structure gate to reflect its documented source/header layout | Repo hierarchy doc says not to invent root `include/`; CI script currently requires it; corrected bash validator passes | Other missing paths may remain; no placeholder directories were added | High | Verified |
| 3 | Align Pytyliki structure profile with the corrected repository layout | Confirm `src/*.h`, install destinations in CMake, current tests and fixture paths; profile now documents this | Do not reorganize source or create placeholder directories | High | Verified |
| 4 | Add focused checks for structure profile and localization claims | Existing structure validator passes; localized README checker now passes all four editions and local links | Translation meaning still needs human review | Medium | Verified |
| 5 | Re-run Pytyliki structural, markdown-link and targeted native checks | Git Bash structure check, localized README checker and `git diff --check` pass; full native build and PR CI remain pending | GitHub Actions has 25 runs queued/pending for the new PR SHA | Medium | In progress |
| 6 | Capture Actions status on current main SHA across all nine repositories | `git ls-remote` main refs plus push-event run snapshots gathered for all nine repositories | Run queries return up to 100 entries and can include cancelled/retried jobs; do not equate the snapshot with a complete history | Medium | Verified |
| 7 | Diagnose root causes of mainline CI failures across repositories | SAM main failure traced to SHA-1 checkout initialization against a SHA-256 repository; other repositories still need job-log analysis | Failures span native, contract, security, and branding workflows; prioritize first-party blockers | Medium | In progress |
| 8 | Prepare focused fix branches/PRs for confirmed CI defects | Pytyliki #558 corrects layout/localization gates; SAM #20 updates SHA-256-compatible checkout; both drafts await CI | Keep both drafts open until current-head checks pass; do not bypass repository gates | Medium | In progress |
| 9 | Audit security, workflow permissions, protections, docs, dependencies and inter-repo contracts | Per-repository configs, GitHub rulesets and local checks | Connector may lack protection/ruleset read access | Low | Predicted |
| 10 | Publish a truthful per-repository status and next work queue | Verified commits, CI URLs, merge results and blockers | Scope may exceed one implementation pass; distinguish PARTIAL/BLOCKED | High | Predicted |

## Known / Inferred / Unknown

- **Known:** nine `Ivan-VHS` repositories are visible to the connected GitHub account. README files have explicit maturity boundaries. At least 617 open PRs are visible, with three repositories capped at 100 results. Several sampled PRs have failing checks.
- **Known:** Pytyliki's existing project hierarchy documentation explicitly says not to invent a root `include/` directory. CMake installs public headers from `src/`; the structure workflow nonetheless requires root `include/`.
- **Known:** SAM uses Git SHA-256 object IDs; checkout v4 caused all 17 jobs of its polyglot workflow to stop at checkout. A SHA-pinned checkout v7.0.0 update is proposed in SAM #20.
- **Inferred:** the structural gate failure is caused by stale repository-layout expectations, independent of the change in Pytyliki #557. The same missing-root-`include/` rule is present on `main`.
- **Unknown:** the complete set of open PRs; current branch protection/rulesets; root cause of most CI failures outside SAM; independent human review of translated README text.

