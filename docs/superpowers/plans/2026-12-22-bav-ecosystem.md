# BAV Ecosystem Integration Implementation Plan

> **For agentic workers:** Use this plan task-by-task. The approved architecture is in docs/BAV_ECOSYSTEM_ARCHITECTURE_V1.md.

**Goal:** Establish one DAK-owned endpoint BAV product with Reaper-owned ecosystem/repository-security contracts and ten repository-native consumer profiles.

**Architecture:** DAK owns endpoint detection bundles and response boundaries. Reaper owns the cross-project consumer contract and canonical Beelzebul repository scanner. Each consumer publishes a declarative profile; native adapters and enforcement follow in separate tested increments.

**Tech Stack:** Existing DAK Java 21/C11 surfaces, Reaper/Python/Java and Reaper-language surfaces, project-native tools, JSON Schema 2020-12, GitHub Actions.

**Spec:** docs/BAV_ECOSYSTEM_ARCHITECTURE_V1.md

## Global Constraints

- .bav remains reserved for signed DAK policy bundles; consumer inventories use security/bav-ecosystem-consumer.v1.json.
- DAK owns endpoint policy; Reaper owns the canonical 66-rule repository policy and repository scanning.
- Consumer manifests are metadata, not executable policy or capability grants.
- Scans are local, bounded and read-only; inspected content is never executed by a scanner.
- Context tags never become malware verdicts or quarantine authorization.
- Missing, invalid or unavailable evidence never becomes clear.
- No new privileged, monitoring, upload or destructive behavior is introduced by this integration.

## Review Focus

- A consumer may claim a component is active when it is only documented: require evidence-backed maturity values.
- A context-only match may be mistaken for malware: keep verdict domains separate.
- A missing or outdated adapter may be mistaken for a clean result: fail to unknown/review.
- A stale policy mirror may continue to run: validate source hashes and policy IDs.
- A manifest may be treated as permission: explicitly deny capability semantics.

---

### Task 1: Canonical consumer schema

**Files:**
- Create: schemas/bav-ecosystem-consumer.v1.schema.json
- Test: schema validation fixtures and a canonical DAK CI validator (next implementation increment)

**Interfaces:**
- Produces: JSON Schema ID DAK.bav.ecosystem-consumer.v1; instance schema literal bav.ecosystem.consumer.v1.

- [ ] Validate required repository identity, role, owner map, component status, consumed/provided contracts and non-goals.
- [ ] Reject unknown properties, invalid owner names, unsupported maturity values and empty component IDs.
- [ ] Add positive, negative, boundary and duplicate-property fixtures.
- [ ] Run the schema validator in DAK CI before publishing profiles.

### Task 2: DAK authority profile and architecture

**Files:**
- Create: security/bav-ecosystem-consumer.v1.json
- Create: docs/BAV_ECOSYSTEM_ARCHITECTURE_V1.md
- Create: docs/superpowers/plans/2026-12-22-bav-ecosystem.md

- [ ] Declare DAK endpoint ownership, exact bundle schema ID and current maturity boundaries.
- [ ] Keep signature verification, bundle activation and privileged enforcement status accurate.
- [ ] Verify profile against Task 1 schema and confirm no claim of kernel enforcement.

### Task 3: Reaper contract and provider profile

**Files:**
- Create: security/bav-ecosystem-consumer.v1.json
- Create: docs/BAV_ECOSYSTEM_CONSUMER_V1.md

- [ ] Declare Reaper as ecosystem contract / repository-security provider, not endpoint scanner.
- [ ] Reference bav.security.report.v1, beelzebul.security.v1 and DAK's exact endpoint/context contract IDs.
- [ ] Preserve the Java Guard, 66-rule policy and AppGuard 666 maturity distinctions.
- [ ] Test report aggregation and context-isolation rules before changing implementation state.

### Task 4: Native consumer profiles

**Files:**
- Create: security/bav-ecosystem-consumer.v1.json in Pytyliki, OPlague, VentuSample, Kaskad, Ynifed, MEMENTO, SAM and Kungen.

- [ ] Declare one narrow role and explicit exclusions for each project.
- [ ] Keep VentuSample offline and free of microphone/monitoring functions.
- [ ] Keep OPlague device/driver evidence read-only.
- [ ] Require SAM security evidence to be fresh and successful before merge eligibility.
- [ ] Validate every profile against the canonical schema.

### Task 5: CI validation and policy mirror integrity

**Files:**
- Modify: each relevant repository's existing BAV/Beelzebul workflow only after checking current workflow ownership and runner dependencies.
- Test: canonical/mirror byte identity and report-contract fixtures.

- [ ] Add offline schema validation without downloading policy at scan time.
- [ ] Check Pytyliki/OPlague/VentuSample/Reaper policy mirrors against Reaper's canonical policy.
- [ ] Check that scanners do not execute scanned content or leak secret values.
- [ ] Run full existing repository test suites; preserve failures explicitly.

### Task 6: Native adapters and endpoint response

**Files:** project-native implementation and tests, planned separately per consumer.

- [ ] Implement DAK endpoint adapter and evidence provenance first.
- [ ] Implement Reaper report compatibility on existing repository scan path.
- [ ] Implement consumer-native adapters incrementally after API and ownership review.
- [ ] Implement privileged containment only with a separate DAK broker, capability model, human approval, audit and restore tests.

### Task 7: Evidence federation

**Files:** future versioned outer-report schema, producer adapters and compatibility tests.

- [ ] Define an outer evidence envelope without replacing component-specific verdicts.
- [ ] Keep malware, repository/SAST, context, privacy and provenance results independently addressable.
- [ ] Derive aggregate state conservatively; any missing/invalid component remains unknown/review.
- [ ] Verify deterministic ordering, compatibility and redaction.

## Completion rule

The current contract/profile increment is a foundation only. Do not call BAV fully integrated until each active adapter has implementation and passing target-specific tests, each workflow is green, and privileged response has been separately verified.
