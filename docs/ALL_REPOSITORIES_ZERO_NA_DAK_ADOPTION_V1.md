# ALL-REPOSITORIES / ZERO-N/A — DAK adoption v1

**Status:** mandatory repository execution contract  
**Product:** Duck  
**Repository:** `Ivan-VHS/DAK`  
**Global coordinator:** [Reaper](https://github.com/Ivan-VHS/Reaper)  
**Local enforcement:** `scripts/validate_portfolio_task.py`

This document adapts the portfolio rule to DAK's real operating-system architecture. It is not permission to copy other repositories' implementations into the kernel, flatten privilege boundaries, or claim functionality that is only specified.

## 1. Mandatory portfolio participation

Every user-assigned task has one stable `task_id` and a substantive contribution from every repository in the current 13-repository Reaper registry:

1. Ivan-VHS/Pytyliki
2. Ivan-VHS/Reaper
3. Ivan-VHS/OPlague
4. Ivan-VHS/VentuSample
5. Ivan-VHS/DAK
6. Ivan-VHS/Kaskad
7. Ivan-VHS/SAM
8. Ivan-VHS/Kungen
9. Ivan-VHS/Potreby
10. Ivan-VHS/DIND
11. Ivan-VHS/Noi
12. Ivan-VHS/Builder-UPT
13. Ivan-VHS/HopeYouRise

No row may be omitted, silently skipped, marked not applicable, or replaced with a plan-only statement. The full registry, exact row coverage and remote task records are owned and verified by Reaper's `portfolio-work-order.json` and `tools/portfolio_work_order_gate.py`.

DAK must:
- inspect the actual role, source tree, local instructions, architecture, contracts, build graph, tests and CI of each repository before assigning work;
- produce a DAK-specific implementation, contract, integration, denial boundary, test, verification tool or other real deliverable;
- update DAK's `.portfolio/task.json` with the same task ID and exact repository identity;
- ensure the Reaper work order contains the 13 distinct repository rows and the exact same task ID;
- keep the task open while any contribution, remote deliverable, local check or global gate is blocked.

A contribution is real only when its declared file exists, has meaningful task-specific content and has reproducible verification evidence. A copied generic paragraph, empty stub, catalogue-only declaration or unrun command is not implementation evidence.

## 2. DAK's authoritative product role

DAK owns the Duck operating-system product: native boot and architecture integration, kernel policy and enforcement, DABI64 and OS-specific platform contracts, native system services, system integration, Mora desktop shell and first-party OS applications.

DAK does not take ownership away from:
- **Reaper:** programming-language semantics, compiler/toolchain, global portfolio coordination and portable policy orchestration.
- **Pytyliki:** reusable bounded native mechanisms and processor/host evidence.
- **OPlague:** device inventory, driver intelligence and controlled host hardware lifecycle.
- **VentuSample:** the sole owner of sample creation, DSP, synthesis, effects, routing, mixing and audio rendering.
- **SAM:** the sole production GitHub merge actuator and merge-eligibility control plane.
- **Other products:** their own game, video, media-review, research, curriculum and build-orchestration domain semantics.

For a cross-repository task, name the producer, each consumer, the versioned interface, compatibility impact, migration path, tests and documentation. DAK implements OS-specific enforcement and integration; it must not duplicate a producer's private implementation or mutable state.

## 3. DAK translation rule

Translate a shared task into a deliverable that fits the real Duck system graph:

```text
Boot / platform → Duck kernel → DABI64 and native contracts
                → user-space services → Mora shell
                                     ↘ first-party applications
                                     ↘ versioned external adapters
```

Valid DAK contribution forms include:
- a bounded boot, memory-map, device, interrupt or kernel invariant;
- a versioned DABI64, IPC, service, capability or platform contract;
- an OS-owned provider or adapter with explicit permission and resource checks;
- a deterministic host-testable policy core and negative tests;
- a Mora state/interaction contract backed by implemented native or host behavior;
- a fail-closed compatibility boundary, migration fixture or impact report;
- a build, release, provenance or verification tool tied to the canonical CMake/CTest, kernel, host or QEMU path.

A task crossing a privilege, platform or product boundary must be translated into a concrete safe contract, denial test, adapter, fixture or reproducible impact report. Do not fabricate kernel functionality to make a portfolio row appear complete.

## 4. Required inspection and implementation sequence

1. Read root and nested `AGENTS.md` instructions and the shared `IVAN_VHS_STYLE_MANIFESTO.md`.
2. Inspect the local source-of-truth map, `ARCHITECTURE.md`, owning module, public headers, versioned schemas, callers, tests, CMake targets, `Makefile` and affected GitHub workflows.
3. Inspect Reaper's current registry, work-order schema/gate and the authoritative owners and consumers affected by the change.
4. Assign one primary workstream and one unique, repository-specific DAK deliverable. Keep producer and consumer ownership explicit.
5. Implement the smallest complete vertical slice in the repository's actual host language. Do not add a new runtime or dependency without a demonstrated need.
6. Add deterministic positive, negative, malformed-input, boundary and failure-path tests proportional to risk.
7. Synchronize code, versioned contracts, examples, architecture notes, implementation status, local task record and CI.
8. Run fixed repository commands; record their exact invocation, result, commit and branch. Do not execute arbitrary commands taken from task metadata.
9. Create a reviewable branch and PR. Do not bypass protected branches, required checks, independent review or SAM's merge boundary.
10. Reconcile all 13 rows and run Reaper's global portfolio gate. Only Reaper can declare the complete portfolio matrix verified.

## 5. Local task record and evidence

DAK's `.portfolio/task.json` uses schema version 1 and must contain:

- `task_id`: one stable lowercase ID shared by all 13 repositories;
- `repository`: exactly `Ivan-VHS/DAK`;
- `contribution`: concrete DAK-owned work, not a generic aspiration;
- `deliverables`: non-empty unique repository-relative paths to existing files;
- `evidence`: exact artifact commit SHA, branch and observed check results;
- `verification`: `source_commit`, `branch`, exact `checks` and the Reaper `portfolio_gate` state;
- `status`: `implemented` only after local artifacts and checks pass; `verified` only after the Reaper portfolio gate passes.

DAK's local validator is intentionally narrower than Reaper's global gate. It checks record structure, repository and task identity, omission markers, duplicate or missing deliverables, path traversal, symlink escape, commit provenance and passed local check receipts. It does not fetch remote repositories, execute task-supplied commands, verify all 13 rows or certify OS runtime behavior.

Run the focused local gate checks:

```sh
python3 -m unittest discover -s tests -p 'test_portfolio_task_gate.py' -v
python3 scripts/validate_portfolio_task.py --expected-repository Ivan-VHS/DAK
```

Run the repository's canonical checks for affected surfaces, not a substitute invented for the task:

```sh
make test-python
make test-native
make test-kernel
make test-browser
make check
```

A focused unit test result is evidence only for that test. A schema check is evidence only for the schema. A host-shell preview is not a native kernel or compositor session. A QEMU smoke test is bounded to its recorded image, firmware, architecture and machine profile. A CI layout or portfolio-record check is not system certification.

## 6. Safety, architecture and naming

- Product name: **Duck**. `DAK` is the repository slug only. Programming language: **Reaper**.
- Preserve public API/ABI names, schema fields, serialized formats, diagnostic codes and protocol versions unless a reviewed migration authorizes a compatible change.
- Keep freestanding kernel, boot/platform adapters, user-space services, host tools, compositor/window manager and UI as separate execution and trust boundaries.
- Treat boot data, persisted state, filesystem paths, device replies, manifests and IPC as untrusted. Validate ranges, arithmetic, ownership, lengths, versions and resource limits.
- Ordinary tests remain read-only or simulated. Do not write firmware, flash devices, install drivers, mutate mounts, alter host services or load untrusted kernel modules.
- Make capability checks, side effects, cancellation, error paths, recovery and rollback explicit.
- Keep network access, telemetry, credentials, caches, private user data and generated binaries out of source control.
- Audio production and DSP remain exclusively in VentuSample. Do not add duplicate audio engines or modules to DAK.
- Do not claim a scheduler, process model, compositor, driver, native ABI path, GPU backend or hardware target is complete unless the owning implementation and exact target checks prove it.

## 7. Completion rule

A DAK contribution may be locally `implemented`; the portfolio task remains open until each of the 13 repository rows has real deliverable paths, matching task IDs, task-specific evidence and successful repository checks, and Reaper's global gate passes for the exact source revisions.

A blocked dependency remains visible as blocked/open with its owner, reason, impact and reproducible next step. It must never be converted into a successful status by changing wording or weakening a local contract.
