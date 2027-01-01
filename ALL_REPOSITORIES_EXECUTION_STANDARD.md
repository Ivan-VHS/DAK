# ALL-REPOSITORIES / ZERO-N/A
**Binding portfolio standard.** Canonical owner: [Reaper](https://github.com/Ivan-VHS/Reaper). Global registry and gate: [portfolio-work-order.json](https://github.com/Ivan-VHS/Reaper/blob/main/portfolio-work-order.json), [execution standard](https://github.com/Ivan-VHS/Reaper/blob/main/ALL_REPOSITORIES_EXECUTION_STANDARD.md).

Every user-assigned task must produce a substantive, role-specific contribution in **all 13 repositories** in the live Ivan-VHS registry. No repository may be omitted, silently skipped, marked "not applicable", or represented only by a mention in a plan.

Keep one authoritative owner for each capability. All other repositories still contribute through a concrete implementation, adapter, contract, integration, test, verification fixture, build/release tool, safety boundary, research evidence, documentation, curriculum/content artifact or recovery work that fits their real architecture. Do not copy the same product implementation everywhere, force an unsafe change, or fabricate a result.

For every task:
1. Reconcile the full 13-repository inventory with GitHub.
2. Define one task ID and one 13-row work order in Reaper.
3. Produce one distinct deliverable in every repository.
4. Update each repository's `.portfolio/task.json` with that task ID, its specific contribution, deliverable paths and evidence.
5. Run each repository's applicable tests/checks and the Reaper portfolio gate.
6. Keep the task open until all 13 contributions and both gates are verified.

Each local task record must contain `schema_version`, `task_id`, exact `repository`, a substantive `contribution`, non-empty `deliverables`, verifiable `evidence`, and `status` (`implemented` or `verified`). Every listed deliverable must exist in that repository. Local GitHub Actions validate this record on pull requests and pushes. Reaper validates the complete portfolio matrix.

No task is complete while any row is missing, blocked, unsupported or unverified. If a requested product change conflicts with a local safety, architecture, licensing or capability boundary, create a safe and useful artifact in that repository (for example a denial test, compatibility contract, adapter, migration plan or reproducible impact evidence); never invent an irrelevant product feature. A blocked row remains incomplete and must be resolved.

## Canonical 13-repository registry
- [Pytyliki](https://github.com/Ivan-VHS/Pytyliki)
- [Reaper](https://github.com/Ivan-VHS/Reaper)
- [OPlague](https://github.com/Ivan-VHS/OPlague)
- [VentuSample](https://github.com/Ivan-VHS/VentuSample)
- [DAK](https://github.com/Ivan-VHS/DAK)
- [Kaskad](https://github.com/Ivan-VHS/Kaskad)
- [SAM](https://github.com/Ivan-VHS/SAM)
- [Kungen](https://github.com/Ivan-VHS/Kungen)
- [Potreby](https://github.com/Ivan-VHS/Potreby)
- [DIND](https://github.com/Ivan-VHS/DIND)
- [Noi](https://github.com/Ivan-VHS/Noi)
- [Builder-UPT](https://github.com/Ivan-VHS/Builder-UPT)
- [HopeYouRise](https://github.com/Ivan-VHS/HopeYouRise)

## Local participation rule

Duck operating-system project: kernel, platform contracts, desktop shell, native services and system integration; repository slug DAK.

Translate each portfolio task into an OS/platform contribution such as a versioned system contract, native service integration, desktop/shell behavior, driver boundary, ABI fixture or host-side system verification without inventing kernel capabilities.


## DAK implementation reference

The mandatory DAK-specific adoption, ownership, safety, evidence and local-gate contract is maintained in [docs/ALL_REPOSITORIES_ZERO_NA_DAK_ADOPTION_V1.md](docs/ALL_REPOSITORIES_ZERO_NA_DAK_ADOPTION_V1.md). The executable local admission gate is [scripts/validate_portfolio_task.py](scripts/validate_portfolio_task.py), with regression coverage in [tests/test_portfolio_task_gate.py](tests/test_portfolio_task_gate.py). Reaper remains the single global owner for the 13-repository work order and gate.
