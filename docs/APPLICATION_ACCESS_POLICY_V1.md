# Universal Application Access Policy v1

**Document ID:** `IVHS-APP-ACCESS-001`  
**Scope:** every application and user-facing tool in every Ivan-VHS repository  
**Normative rule:** every application is a read/write application; no application may be designated globally read-only.

## 1. Universal rule

Every application — desktop, mobile, web, CLI, workbench, system utility, service UI, embedded control panel or sub-application — MUST provide working write capabilities within its own declared application data scope.

An application MUST NOT be labelled, designed, packaged or restricted as a globally `read-only` product. This applies to **every application, every module and every product surface**, not only newly created applications.

Every application must let its operator or user create and persist useful state. At least one end-to-end write workflow is mandatory: create, update, save, append, organize, annotate, configure, record, export, or otherwise commit application-owned data. A user-facing application that cannot make any meaningful write is incomplete and must not be presented as a finished product.

## 2. Minimum application-owned write surface

Each application MUST expose a domain-appropriate, tested set of write operations. Applicable examples include:

- create and save projects, workspaces, documents, sessions, records, tasks, notes or user collections;
- update application preferences, configuration, presets, layouts, runbooks, profiles or project state;
- append logs, evidence receipts, measurement results, history, annotations, bookmarks, learning progress or review notes;
- organize, version, archive, restore, import and export application-owned data;
- generate and save output artifacts such as reports, media, builds, documents, samples or analysis results.

A product does not need meaningless CRUD operations merely to satisfy a checklist. Its write operations must be real, useful and appropriate to its domain. Append-only, immutable or revisioned data models are valid when the domain requires them.

## 3. Read-only is operation-level only

`read-only` MAY describe a specific operation or source where no mutation occurs: for example, host inventory collection, sensor sampling, driver-package parsing, signature inspection, static source analysis, benchmark observation or security scanning.

It MUST NOT describe the application as a whole, the product mode, the user experience or the application suite. Read-only inspection and writable application workflows must coexist in the same product.

## 4. Scope and authorization

Application-owned data writes MUST work through the application's declared storage/workspace capability. The host must enforce the application's data boundary, validate inputs, handle failures, preserve user data and report the result.

Writes that affect resources outside the application's own data scope — operating-system state, drivers, firmware, hardware registers, other users' files, external services or production infrastructure — use separate typed, scoped and auditable capabilities. Consequential external operations require explicit approval and appropriate platform authorization, integrity verification, recovery and post-action checks.

This separation is not a reason to make the application read-only. It distinguishes ordinary application work from external/system effects.

## 5. Domain integrity

A writable application does not gain permission to corrupt canonical or protected domain data. Where required, use separate user-owned drafts, overlays, annotations, proposals, revisions or append-only records. Examples include approved curriculum content, mathematical proof provenance, immutable audit evidence, security policy baselines and merge-protection rules.

The application remains write-capable for its own legitimate state while protected source records retain their own ownership and change controls.

## 6. Implementation and release gates

Every application manifest and product specification MUST identify its application-owned writable resources and supported write workflows. Every feature's implementation maturity remains evidence-based.

If an application's write backend is missing, mark the affected write capability `specified`, `planned`, `partial` or `missing` as appropriate. Do NOT mark the entire application `read-only`. A product cannot be called complete/release-ready until at least one core write workflow passes an end-to-end persistence test.

Acceptance tests MUST cover, as applicable:

1. create/update or append of application-owned state;
2. persistence across restart or a documented recovery boundary;
3. invalid input, permission denial, storage failure and cancellation;
4. no unintended writes outside the declared application scope;
5. audit/version/recovery behavior where the data model requires it.

## 7. Conformance language

Use `application_access: read_write` for the application-level access model when a machine-readable field is introduced through a versioned schema. List operation-level read-only behavior separately. Do not silently change existing schema versions; migration must be versioned and tested.

**Non-conforming:** "This application is read-only."  
**Conforming:** "This application supports saving its own workspaces and reports. Its hardware inventory operation is read-only; privileged device changes use a separately authorized adapter."

This policy is normative across the Ivan-VHS ecosystem and takes precedence over local wording that assigns a whole application a read-only mode.
