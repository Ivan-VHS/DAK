# RFC-XXXX: <ecosystem or kernel contract change>

- **Status:** Draft | Proposed | Accepted | Rejected | Deferred | Superseded
- **Owner:** <maintainer/domain>
- **Created:** YYYY-MM-DD
- **Affected repositories:** <exact owner/name list>
- **Affected contract IDs:** <schema/ABI/policy IDs>
- **Security review:** Required | Not required (explain)

## Problem and desired outcome

Describe the integration gap, failure mode or compatibility requirement, supported by source/test/CI evidence.

## Ownership and trust boundaries

Separate Reaper policy/planning, Pytyliki/KREMNIY hardware descriptions and layout, DAK kernel/runtime authority, and Repository OS source/package/artifact responsibilities.

## Contract changes

Pin exact schema IDs/versions, target triples, ABIs, object formats, state transitions, capability requests, diagnostic codes and provenance fields.

## ABI and artifact compatibility

Describe SYSV64/DABI64 or other ABI conversion requirements. State whether direct loading is prohibited, whether a reviewed adapter or recompilation is required, and how artifacts are qualified.

## Security and capabilities

Identify the DAK broker/adapter that grants authority. A plan, manifest, target profile or artifact declaration cannot grant capabilities by itself. Document privilege boundaries, resource budgets and audit evidence.

## Repository OS lifecycle

Describe source revision, build profile, dependency pins, package identity, artifact digest, signature/provenance, publication and rollback. Keep engineering repositories distinct from package repositories.

## Migration and versioning

List repository changes in dependency order, exact submodule pin updates, compatibility windows, SemVer impact and deprecation steps.

## Conformance evidence

List cross-repository positive/negative fixtures, ABI/layout and ELF checks, reproducible build hashes, CI workflows and the exact acceptance evidence required before adoption.

## Rollback and incident handling

Describe how to reject or revoke artifacts, revert pins and restore the prior contract safely.

## Open questions

- <question, owner and evidence needed>
