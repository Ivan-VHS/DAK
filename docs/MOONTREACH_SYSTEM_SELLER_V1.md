# MoonTreach — DAK System Seller v1

## Product outcome

MoonTreach is DAK's delivery-intelligence control plane. It turns repository activity into an explainable path from source change to a safe, evidence-backed operating-system release:

1. Map changed files to DAK system components and their dependency graph.
2. Select the narrowest justified regression set; expand to the full suite for critical or unmapped changes.
3. Calculate transparent risk and product-impact metadata for every pull request.
4. Build non-overlapping merge waves so independent work can proceed without concurrent changes to shared system components.
5. Admit only exact-head, same-repository, reviewed, clean and fully verified pull requests to the existing DAK merge conveyor.
6. Admit a stable update only when its source SHA matches main and signature, provenance, target, QEMU boot and rollback evidence are present.

The goal is to make DAK feel like a continuously improving system rather than a collection of disconnected repositories and CI workflows.

## Ownership

MoonTreach is a planner and evidence evaluator, not a second merge bot or privileged updater. The existing Verified Auto-Merge and Merge Conveyor workflows remain the only merge authority. The DAK delivery and update services remain the only release/installation authorities.

MoonTreach never runs repository code, never approves reviews, never writes a system slot, never bypasses branch protection and never reboots the machine. A planned queue wave is a recommendation, not a merge command.

## CLI

After installing the DAK package:

    dak-moontreach --collect-live --report-only --output build/moontreach-report.json
    dak-moontreach --snapshot snapshot.json
    dak-moontreach --snapshot snapshot.json --output build/moontreach-report.json

The live collector uses GitHub REST and GraphQL read-only APIs to discover open PRs, changed files, exact-head check runs and commit statuses, reviews, unresolved review threads, and mergeability. It reads GITHUB_TOKEN or GH_TOKEN from the environment. The token should have only contents:read, pull-requests:read and checks:read permissions. A tokenless run may still collect public REST metadata, but cannot verify review threads and will fail closed on merge admission.

Alternatively, supply a normalized GitHub snapshot conforming to dak.moontreach.snapshot.v1. It contains the current repository and main SHA, PR head SHAs, changed files, exact-head check runs, reviews, unresolved review-thread counts, mergeability and optional release evidence.

The default policy is distribution/moontreach-system-seller-policy.v1.json. The output contract is dak.moontreach.report.v1.

## Change graph and test impact

Each component declares path patterns, criticality, priority, dependencies and owned tests. A changed component marks all reverse dependants as affected because a dependency change can change their behavior too.

Unmapped paths are not silently ignored: they force the full suite. Boot, kernel, ABI, memory, security, drivers, storage, toolchain and delivery are full-suite components. Every report explains why the full suite was selected and lists the named test targets.

A path map is a routing contract, not proof that a selected test exists or passed. CI must verify test paths and execute commands independently.

## Merge queue

Eligible PRs are packed into bounded waves. Two PRs cannot share a wave when their affected component sets overlap or when one affected component depends directly on the other's. The configured parallelism is capped at 16.

Eligibility requires an open, non-draft PR targeting the protected main branch; source repository exactly Ivan-VHS/DAK; GitHub-confirmed mergeable=true and mergeable_state=clean; verification SHA exactly equal to the current PR head SHA; all required CI checks successful on that exact SHA; required reviewer approval attached to that exact SHA; and zero unresolved review threads.

Missing or stale evidence blocks admission. MoonTreach emits the reason rather than trying to repair, merge or bypass it.

## Stable release admission

A stable update candidate is admitted only when:
- the source repository and protected branch match policy;
- the release source SHA equals the snapshot's current main SHA;
- a valid SHA-256 artifact digest is present;
- artifact signature and build provenance have been verified;
- the target profile is verified;
- required QEMU boot and rollback tests have passed;
- the build workflow identity matches the existing Publish DAK delivery channel workflow, which signs stable OCI digests and emits build provenance.

This admission receipt is not itself a signed artifact or a system installation. A separate privileged updater must independently verify the signature/provenance and stage only into an inactive A/B slot. Boot-health confirmation and rollback remain mandatory. No automatic reboot is permitted.

## Evidence and maturity

The report distinguishes analysis from execution. A PR marked ready is ready for the existing verified merge conveyor, not automatically merged. A release marked admitted satisfies the declared input contract; the underlying verifier must supply genuine, revision-bound evidence.

MoonTreach v1 provides a deterministic planning/evaluation library, a read-only GitHub collector, and a CLI. It does not dispatch CI jobs, perform merges or install updates. Stable release evidence is intentionally supplied by a trusted release verifier; MoonTreach does not infer signatures or provenance from a workflow name or green check. Those integrations use existing DAK privileged services rather than duplicate authority.
