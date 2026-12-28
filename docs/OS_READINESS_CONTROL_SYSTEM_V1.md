# DAK OS Readiness Control System v1

## Purpose

This control system answers four separate questions without mixing them together:

1. What is in the DAK OS scope?
2. What is currently implemented, specified or host-only?
3. Which acceptance criteria are still open, and what evidence is required to close them?
4. What must pass before DAK can be called a complete, installable operating system?

It extends the existing canonical sources. It does not replace or duplicate the full-system roadmap or the 1,853-row OS component inventory.

## Sources of truth

| Data | Canonical source | Meaning |
|---|---|---|
| Ten critical implementation domains | .architecture/full-system-roadmap.v1.json | Current technical boundary, dependencies, next gate, acceptance criteria and evidence paths |
| Component scope | contracts/os/os_component_inventory.v1.csv | Catalogued components, owner layer and kernel boundary |
| Component counts | contracts/os/os_component_inventory.v1.meta.json | Inventory metadata and layer/domain totals |
| Delivery progress | .architecture/os-readiness-progress.v1.json | Evidence-backed qualification stage, criterion status, blockers and release-gate status |

A component in the inventory is catalogued, not necessarily implemented. A policy module, host program, screenshot or source file does not prove a native kernel capability.

## Evidence ladder

Each domain has a qualification stage in the progress ledger:

- planned — work has not reached an approved implementation contract.
- specified — contract, boundaries and acceptance criteria are defined.
- host_tested — host-side tests cover the contract or tooling; no native OS behavior is implied.
- native_partial — some native implementation exists, with material gaps remaining.
- native_implemented — the required native implementation exists and has passing verification evidence.
- qemu_verified — the target boot path and behavior pass QEMU tests, including negative cases.
- hardware_qualified — a documented physical device/firmware profile passes the relevant acceptance and recovery tests.

The source roadmap's maturity field remains authoritative for the current architectural boundary. The qualification field is a separately recorded delivery milestone. Do not promote it just because a file exists.

## How to run

From the repository root:

~~~sh
python tools/os_readiness.py
python tools/os_readiness.py --json-out build/os-readiness/report.json
python tools/os_readiness.py --markdown-out build/os-readiness/report.md
python tools/os_readiness.py --json-out build/os-readiness/report.json --markdown-out build/os-readiness/report.md
python -m unittest discover -s tests -p "test_os_readiness.py" -v
~~~

The audit is read-only. It checks:

- roadmap structure, valid maturity values and dependency cycles;
- existence and containment of every current evidence/verification path;
- inventory IDs, row count and owner-layer totals against the metadata file;
- progress references against the exact acceptance criteria in the roadmap;
- evidence paths for in-progress and verified records;
- verification result, method and commit for every verified record.

Exit codes: 0 means the register is structurally valid; 2 means the register is inconsistent or its evidence paths are invalid; 3 means --require-release-ready was requested but one or more release conditions remain open.

## Updating progress safely

Edit .architecture/os-readiness-progress.v1.json.

A missing criterion entry means not_started. To record work in progress:

~~~json
{
  "status": "in_progress",
  "evidence": ["tests/test_memory_manager.c"]
}
~~~

To mark a criterion verified, include an existing evidence file and the passing verification record tied to the commit that contains the evidence:

~~~json
{
  "status": "verified",
  "evidence": ["build/evidence/qemu-memory-map.log"],
  "verification": {
    "method": "qemu",
    "result": "pass",
    "commit": "0123456789abcdef0123456789abcdef01234567",
    "run_url": "https://github.com/Ivan-VHS/DAK/actions/runs/123456789"
  }
}
~~~

run_url is optional for locally captured QEMU or hardware evidence. The evidence path and commit are mandatory. Accepted verification methods are host, native, qemu, hardware, security and ci.

When promoting a domain to native_implemented, qemu_verified or hardware_qualified, provide qualification_evidence and qualification_verification using the same verification structure. For example, a domain is not qemu_verified merely because the QEMU test script exists: the run must pass and its log must be committed.

Record blockers in the domain's blockers array and a concise decision or limitation in notes. Keep each item factual and link evidence instead of using optimistic labels such as done or complete.

## Release conditions

The report returns RELEASE_READY only when all of the following are true:

1. Every critical domain is qemu_verified or hardware_qualified.
2. Every acceptance criterion in all ten domains is marked verified with evidence and a passing verification record.
3. All nine final release gates are verified:
   - boot to a native interactive session;
   - persistent storage survives reboot;
   - supported device baseline;
   - installer tested in BIOS and UEFI disposable disks;
   - authenticated boot chain and tamper rejection;
   - atomic update and rollback under interruption;
   - recovery with user-data preservation;
   - documented hardware/firmware qualification matrix;
   - reproducible release provenance, hashes, SBOM and license notices.

This is deliberately stricter than a successful kernel build or a bootable ISO. An ISO boot, host desktop, policy test or single QEMU profile does not establish a complete installable OS.

## Dashboard

Serve the repository root locally:

~~~sh
python -m http.server 8765
~~~

Open http://127.0.0.1:8765/os-readiness/.

The dashboard is a static, offline-friendly view of the same roadmap, inventory metadata and progress ledger. It does not edit the ledger in the browser; progress changes are reviewed as normal source-control changes.

## CI

The os-readiness workflow runs the audit and its regression tests on pushes, pull requests and manual dispatch. It publishes JSON and Markdown reports as a build artifact. CI validates the integrity of the register but does not fail merely because the OS is still under development.
