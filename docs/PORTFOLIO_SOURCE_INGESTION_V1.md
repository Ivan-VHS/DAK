# Portfolio source ingestion v1

Observed on 2026-12-26 from the connected `Ivan-VHS` GitHub account.

## Scope

The source inventory covers the eight non-DAK repositories visible in the account: Pytyliki, Reaper, OPlague, VentuSample, Kaskad, SAM, Potreby and DIND. Kungen is excluded. Recursive Git trees were inspected for all eight repositories; the recorded entry counts include hidden tracked paths and dotfiles.

## What this change does

- Adds `federation/portfolio-sources.v1.json` as an exact upstream-head and DAK-materialization inventory.
- Adds a JSON Schema for that inventory.
- Registers DIND as a Mora external workbench using its upstream `integrations/mora-app.json` descriptor. Its status is explicitly panel-only and not activated.
- Removes duplicate OPlague, Pytyliki, Reaper and VentuSample Gitlinks under `federation/`; their only source checkout path is `ecosystem/`. Removes the stale `projects/kaskad` submodule entry while preserving the DAK-owned reference directory.
- Removes Kungen from the active Mora workbench catalogue, Duck ecosystem registry and portfolio-audit checkout workflow.
- Pins all eight in-scope upstream checkouts used by the audit workflow to their observed commit IDs, including the SHA-256 sources.
- Preserves the existing SAM, Kaskad and Potreby workbench/source records and all DAK-owned project overlays.
- Does not build, launch or execute upstream content.

## Materialization status

Four upstream sources have one canonical Git submodule each under `ecosystem/`: Pytyliki, Reaper, OPlague and VentuSample. Their current DAK gitlinks are retained unchanged; duplicate federation gitlinks have been removed. The inventory records the newer upstream `main` heads separately; advancing the pins requires provenance, ABI, overlay and CI review.

Kaskad remains a mathematics-first external authority. DAK currently keeps a reference under `projects/kaskad`; its local README says this is a repository link, not a native launchable checkout. Mathematical definitions, claims and proof records must remain owned by Kaskad.

Potreby already has a substantial DAK-owned user-space integration snapshot under `projects/potreby`, an Illidia entry and a separate immutable source reference. Its upstream source uses SHA-256 object identifiers; the recorded current main head is an observed upstream revision, not a replacement of the older source snapshot used by DAK. Existing license/asset-provenance review gates remain in force.

SAM currently has a README placeholder under `projects/sam` and a panel-only Mora specification. SAM is a release governance/control plane, not a kernel service. GitHub remains the merge authority; the Mora panel must not receive credentials or mutation permissions.

DIND publishes a Mora app descriptor and a Reaper-native production-planning source. DAK registers it for panel-only discovery. The currently documented DIND pipeline creates validated work orders; actual provider inference, media transfer, compositing, rendering and encoding require a separately installed and approved host adapter. A descriptor is not a running studio integration.

## Why SHA-256 sources are references, not ordinary gitlinks

The DAK superproject currently uses SHA-1 Git object IDs. Potreby, SAM and DIND expose 64-hex SHA-256 commit IDs. Git's hash-transition design describes distinct object names and the translation needed when converting recorded submodule pointers. This change therefore records immutable SHA-256 source references instead of writing incompatible gitlink IDs. See the [Git hash-function transition design](https://git-scm.com/docs/hash-function-transition) and [Git submodule model](https://git-scm.com/docs/gitsubmodules).

## Kungen exclusion

Kungen is excluded from the eight-repository source inventory, Mora external workbench catalogue, Duck ecosystem registry and portfolio-audit checkout workflow. Any pre-existing DAK-owned historical material is left untouched.

## Runtime and security boundary

No upstream source is implicitly compiled, loaded or launched. Mora external workbenches remain panel-only, remote content loading remains disabled, and external process launch remains disabled. Any future adapter must have a versioned contract, license/provenance review, bounded inputs, explicit user initiation, least privilege, tests and rollback. A source pin or panel descriptor is not evidence of functional runtime integration.

## Verification still required

This PR is an inventory and discovery integration slice, not a claim that every upstream feature is implemented in Duck. The affected DAK build, JSON-contract workflows, native Mora tests and each supported workbench's own test suites must pass before maturity can be raised. Upstream revisions must be brought into the existing pinned checkouts through a separate reviewed update.
