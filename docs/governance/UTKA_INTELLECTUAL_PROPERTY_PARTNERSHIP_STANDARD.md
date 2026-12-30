# UTKA Intellectual Property & Partnership Standard

**Standard ID:** UTKA-IPPS-001  
**Version:** 1.0 (proposed for review)  
**Status:** Pull-request proposal; not yet adopted  
**Prepared:** 27 December 2026  
**Stewardship scope:** Ivan-VHS project ecosystem  
**Canonical home:** `Ivan-VHS/DAK` — `docs/governance/UTKA_INTELLECTUAL_PROPERTY_PARTNERSHIP_STANDARD.md`

> **Legal and adoption notice.** This is an ecosystem governance standard and operating framework. It is not a signed license, assignment, transfer of copyright, partnership contract, warranty, or legal opinion. It takes effect for a project only after approval by that project's authorized rights holder or maintainer and recording of adoption in that repository. It does not grant rights in any code, media, data, model, brand, or other material beyond the rights already granted by the applicable license or a separate written agreement. Obtain qualified legal review before using it as the basis for an executed commercial deal.

---

## 1. Purpose

The UTKA Intellectual Property & Partnership Standard (UTKA-IPPS) establishes one consistent way to identify, protect, license, distribute, contribute to, and commercially collaborate around the projects in the Ivan-VHS ecosystem.

It is designed to make the ecosystem easier to work with while preserving the independence of each project, the rights of each author and third-party rights holder, and the permissions already granted by each repository's published license.

The standard provides:

- a single project and rights register;
- a hierarchy for resolving license and ownership questions;
- approved distribution and commercial partnership models;
- contributor, provenance, and third-party material requirements;
- rules for marks, product identity, data, media, and AI-assisted outputs;
- release, audit, approval, and contract workflows;
- a common minimum schedule for commercial agreements.

## 2. Scope and project register

### 2.1 Covered projects

This proposal covers the following ten repositories visible in the connected Ivan-VHS GitHub account at the time of preparation:

| Project | Canonical repository | License / current position | Important scope note |
|---|---|---|---|
| Pytyliki | [Ivan-VHS/Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | MIT (`LICENSE`) | C11 host-inspection workstation, bounded measurements and Embedded C workflows. |
| Reaper | [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper) | Apache-2.0 (`LICENSE`) | Language, compiler/runtime, Studio and toolchain. |
| OPlague | [Ivan-VHS/OPlague](https://github.com/Ivan-VHS/OPlague) | Apache-2.0 (`LICENSE`) | Windows device, driver-package and evidence inspection. |
| VentuSample | [Ivan-VHS/VentuSample](https://github.com/Ivan-VHS/VentuSample) | Apache-2.0 (`LICENSE`) | Audio generation, DSP, arrangement and rendering. |
| DAK | [Ivan-VHS/DAK](https://github.com/Ivan-VHS/DAK) | Rights reserved for original DAK content; root `LICENSE` grants no general reuse permission | Platform/kernel/desktop and source-portfolio integration host. |
| Kaskad | [Ivan-VHS/Kaskad](https://github.com/Ivan-VHS/Kaskad) | Apache-2.0 (`LICENSE`) | Mathematical research corpus and K3 system. |
| SAM | [Ivan-VHS/SAM](https://github.com/Ivan-VHS/SAM) | Apache-2.0 (`LICENSE`) | GitHub pull-request auto-merge control plane. |
| Kungen | [Ivan-VHS/Kungen](https://github.com/Ivan-VHS/Kungen) | Apache-2.0 (`LICENSE`) | Karate handbook, authored learning method and digital library. |
| Potreby | [Ivan-VHS/Potreby](https://github.com/Ivan-VHS/Potreby) | Apache-2.0 (`LICENSE`) | Fighting-game code, data, characters and game assets. |
| DIND | [Ivan-VHS/DIND](https://github.com/Ivan-VHS/DIND) | Apache-2.0 (`LICENSE.rpr`, SPDX identifier `Apache-2.0`) | Reaper-native AI production work orders and host-adapter interfaces. |

The table records the license evidence inspected for this proposal. A project's actual license files, file-level notices, third-party notices, and the specific version being distributed remain authoritative. Re-check the repositories before each release or commercial agreement.

### 2.2 DAK source portfolio

The DAK repository records eight upstream source trees as ordinary tracked files under `source-portfolio/`: Pytyliki, Reaper, OPlague, VentuSample, Kaskad, SAM, Potreby, and DIND. Kungen is a covered ecosystem project but is not listed as part of that source-portfolio.

The DAK federation manifest records each upstream repository, pinned commit, source path, license identifier, and original license-file path. Those records are provenance metadata, not a new license grant.

**Federation rule:** importing, mirroring, vendoring, packaging, or synchronizing an upstream project into DAK does not transfer its copyright to DAK and does not replace its upstream license. Preserve the upstream license and notices at their original paths, retain source/commit provenance, and keep DAK-owned files clearly separated from imported material.

### 2.3 Scope of protected material

For every project, distinguish at least these classes:

1. software source code, object code, build scripts, interfaces, schemas and tests;
2. documentation, research text, curricula, examples and tutorials;
3. artwork, icons, screenshots, fonts, layouts, logos, names and other brand assets;
4. sound recordings, samples, presets, compositions, voice, video, animation and other media;
5. datasets, benchmarks, reports, telemetry and user-provided information;
6. model weights, inference engines, external APIs, SDKs and other third-party components;
7. partner-created work, commissioned deliverables and contributor submissions.

A repository-level software license must not be assumed to cover every item in these categories. Apply the notice or agreement attached to the individual material.

## 3. Governing principles

### 3.1 Rights follow the actual rights holder

The project author, employer, client, contributor, artist, model provider, dataset publisher, or other rights holder retains whatever rights they have not expressly granted. A maintainer may grant only rights that the maintainer or represented entity is authorized to grant.

The UTKA name, the existence of a GitHub organization/account, repository administration, or inclusion in DAK does not itself establish ownership of every project or asset.

### 3.2 Existing license grants are preserved

For MIT- and Apache-2.0-covered material, permissions already granted under those licenses remain available to every recipient who complies with their terms. This standard must not:

- add a commercial fee or approval gate to use already permitted by the published license;
- prohibit redistribution or modification that the license permits;
- impose downstream restrictions inconsistent with the published license;
- claim that a separate commercial contract is required to exercise rights already granted to the public;
- remove, replace, or obscure copyright, patent, attribution, or license notices.

Commercial contracts may govern separate services, support, warranties, branding, confidential information, newly commissioned work, and materials not included in the open-source grant. Clearly identify those separate scopes.

### 3.3 No implied cross-license

A license in one repository does not automatically license another repository, another project's artwork, a shared brand, a model, a dataset, or a bundled third-party component. Shared use requires a traceable license, permission, or signed agreement covering the relevant material.

### 3.4 No silent relicensing or assignment

Changing a project's license, assigning copyright, granting exclusivity, or granting rights beyond the existing license requires confirmation from all relevant rights holders and a documented written instrument. A pull request, issue, sponsorship, informal message, or repository transfer must not be treated as a copyright assignment.

### 3.5 License terms and project status must be truthful

Public visibility is not itself permission. Conversely, where an open-source license applies, the project must not describe that material as closed or subject to private approval contrary to the license. Project pages, package metadata, release notes, documentation and distribution bundles must state the correct license and any separate asset restrictions.

## 4. License hierarchy and conflict resolution

Apply the following order to the specific material under review:

1. **Mandatory law and court orders** applicable to the parties and use.
2. **A valid, signed agreement** that expressly identifies the material and rights it covers, but only to the extent it can lawfully coexist with prior grants and third-party rights. It cannot revoke rights already granted to downstream recipients.
3. **The applicable repository license** for the code or other work that it expressly covers, including the exact version distributed.
4. **File-level, asset-level, dependency, model, dataset, font, media, or provider terms** for materials with their own notices or restrictions.
5. **This standard and project-specific governance documents**, which set internal process and partnership expectations but do not override the instruments above.

When scope is uncertain, stop the proposed use or release of the disputed material, preserve the evidence, identify the rights holder, and obtain written clarification. Do not silently choose the most permissive interpretation.

## 5. Distribution models

The following models form the ecosystem's common distribution vocabulary. Their availability for each project depends on the current repository license and the rights in the exact materials being distributed.

| Model | Minimum governance requirement |
|---|---|
| Source distribution | Preserve the applicable license, copyright notices, attribution, modification notices and provenance. |
| Binary / package distribution | Include the required license and notices in the package or accompanying materials; record versions and dependencies. |
| Modified fork / derivative | Identify changed files and retain all required upstream notices; comply with the underlying license. |
| Internal enterprise deployment | Document the legal entity, users, environments, security responsibilities and support scope if a separate service is provided. |
| Commercial product / OEM / embedded bundle | Inventory every included component and asset; separate open-source rights from separately licensed brand, content, services or proprietary components. |
| Hosted service / SaaS | Document data roles, processing, security, retention, service availability, support and customer exit. The code license remains independently applicable. |
| White-label / reseller distribution | Obtain explicit brand permission; define downstream notices, sublicensing chain, update obligations and customer support. |
| Media / content distribution | Confirm asset ownership, source permissions, performer/model releases where applicable, territory, term, platforms and commercial use. |
| Research / educational distribution | Preserve authorship, citations, dataset provenance, version and distinction between evidence, hypothesis and proven result. |
| Private evaluation / restricted access | Use only for material whose rights holder can lawfully restrict access; state permitted users, purpose, duration, confidentiality and deletion/return obligations. |

### 5.1 Open-source project distribution

For MIT or Apache-2.0 components, use the actual license text and required notices. A paid download, support plan, hosting offer, integration, warranty, or convenience service may be sold separately, but payment must not be presented as a condition for the open-source permissions already granted.

### 5.2 DAK distribution

The original DAK repository content is currently recorded as having no general reuse license. Until the rights holder publishes a license or signs a specific agreement, do not grant public source redistribution, commercial forks, OEM preload, white-label use, or other reuse of original DAK material.

This restriction does not cancel permissions attached to upstream source-portfolio components. Treat every imported tree according to its own license and provenance.

### 5.3 DIND distribution

DIND's `LICENSE.rpr` declares SPDX `Apache-2.0`. Apply Apache-2.0 to material covered by that notice and preserve it in distribution. The license does not convey rights to external model weights, third-party media, provider accounts, datasets, or generated deliverables that have separate terms.

## 6. Collaboration models

The ecosystem may collaborate through the following models:

### 6.1 Community contribution

Use issues, discussions, pull requests, tests, translations and documentation contributions under the contribution rules of the target repository. Contributors must have authority to submit the material and disclose third-party dependencies or restrictions.

### 6.2 Paid engineering and commissioned work

Use a statement of work (SOW) describing deliverables, milestones, acceptance criteria, fees, existing IP, newly created IP, source delivery, maintenance and termination. State clearly whether new work is assigned, licensed, or retained by the contractor; do not rely on an ambiguous invoice or pull request.

### 6.3 Technology and integration partnership

Record the interfaces, version compatibility, responsibilities, test evidence, security contact, change notifications, maintenance window and support boundary. Neither party may imply endorsement by the other without written brand approval.

### 6.4 OEM, platform and reseller partnership

Define supported products and versions, permitted distribution channels, geography, deployment limits, update and vulnerability obligations, sublicensing chain, branding, customer support, fees and termination/transition arrangements.

### 6.5 Research and education partnership

Define authorship, citation and acknowledgement, dataset provenance, review responsibilities, publication timing, confidentiality, student/contributor rights and rights to reuse results or teaching materials.

### 6.6 Sponsorship and grants

Record the sponsor, amount or in-kind support, intended purpose, acknowledgement requirements, reporting, conflicts of interest, and any deliverables explicitly purchased. Sponsorship alone does not confer code ownership, exclusivity, editorial control or commercial distribution rights.

### 6.7 Support, consulting and managed services

State the supported version range, service hours, response targets, escalation path, service exclusions, security obligations and fees. Do not promise an SLA unless it appears in an executed agreement.

## 7. Contributor and inbound IP policy

1. Contributors must submit original work or material for which they have sufficient written permission.
2. Contributors must identify third-party code, snippets, assets, fonts, datasets, model outputs, media, generated files and external SDKs, with the corresponding license or permission evidence.
3. Contributions to an MIT or Apache-2.0 repository are accepted under the repository's applicable contribution and license terms. No copyright assignment is implied by submitting a PR.
4. If a project needs rights beyond the published license (including exclusivity, assignment, proprietary relicensing, or a separate commercial edition), obtain a separate signed agreement from every relevant rights holder before relying on those rights.
5. A maintainer may request a Developer Certificate of Origin sign-off or a narrowly scoped Contributor License Agreement through a documented repository policy. Such a requirement must be prospective, clearly explained, and reviewed for compatibility with the project's existing license; it must not be used to claw back existing public grants.
6. Do not merge submissions that have unclear ownership, conflicting license terms, undisclosed copied material, or an incompatible third-party license. Quarantine the contribution and ask for clarification.
7. Record the contributor, contribution reference, review decision, license basis and any separate permission in the project's contribution or release records.

## 8. Third-party software, assets and supply chain

Every release must maintain a practical inventory of included dependencies and assets. Use an SBOM or equivalent machine-readable inventory where appropriate. At minimum, record:

- component or asset name, version and source;
- copyright owner or author where known;
- SPDX license identifier or a reference to the permission document;
- repository/file path and whether modified;
- required attribution, notice or redistribution conditions;
- whether the item is bundled, dynamically linked, fetched at runtime, or merely referenced;
- reviewer and review date for any exception.

Preserve upstream `LICENSE`, `NOTICE`, patent, attribution and copyright files. Keep a third-party notices bundle for releases that combine multiple projects. Never assume that an SDK, plugin, driver, font, model, data source, sample pack, screenshot, game sprite, soundtrack or provider API can be redistributed just because it is present in a working tree.

## 9. Project-specific IP safeguards

| Project | Required special handling |
|---|---|
| Pytyliki | Treat host inventory, benchmark reports and customer machine data separately from code. Reports do not certify hardware or imply ownership of user data. Preserve toolchain and SDK notices. |
| Reaper | Distinguish the language/toolchain and ImageForge integration code from external model weights, datasets, model services and provider APIs. Project branding is separate from Apache-2.0. |
| OPlague | Distinguish inspection software from Windows components, driver packages and vendor binaries. A metadata match is not compatibility certification or vendor endorsement. |
| VentuSample | Separate DSP/application code from samples, presets, impulse responses, third-party plugins, sound libraries and user-created recordings. Do not promise that generated audio is copyright-clear without a rights review. |
| DAK | Separate original DAK platform work from every imported upstream tree. Preserve the upstream license in each source-portfolio path. No public reuse rights in original DAK files are granted by this standard. |
| Kaskad | Preserve research provenance and record status: assumption, conjecture, computation, counterexample or proof. Finite computation must not be represented as a formal proof. |
| SAM | Protect GitHub credentials, installation permissions, repository data and audit records. Do not market merge automation as bypassing repository protection or guaranteeing correctness. |
| Kungen | Separate handbook software from third-party photographs, video, music, federation marks, externally authored technique material and instructor credentials. Do not imply federation approval or recognized certification without written authorization. |
| Potreby | Maintain separate provenance for game code, character names/designs, sprites, animations, portraits, audio, voices, fonts, merchandise and imported assets. A code license does not automatically grant all character or merchandising rights. |
| DIND | Separate orchestration and work-order code from model weights, provider services, prompts, source references, generated media, voice/music and final deliverables. Each production deal must allocate input/output rights and approval responsibilities. |

## 10. Brand, marks and public statements

- A software license does not by itself grant a general right to use project names, logos, product marks, visual identities, domains, or other branding.
- Use project names only as reasonably necessary to identify the origin or compatibility of the software, consistent with the applicable license and law.
- Any co-branding, white-label, endorsement, logo placement, press release, case study, certification claim or partner badge requires prior written approval from the relevant brand rights holder.
- Do not describe a partner as an official distributor, certified integrator, exclusive representative, or endorsed provider unless a signed agreement expressly grants that status.
- Do not imply that UTKA is a registered legal entity, trademark owner, or contracting party unless that status has been verified and documented.

## 11. Data, privacy, security and AI-assisted work

1. Identify the data controller/processor roles and purposes before a partner handles personal data or confidential customer data. Execute any required data-processing or confidentiality agreement before transfer.
2. Apply least privilege to repository tokens, CI credentials, provider keys and production accounts. Do not store secrets in source code, public issues, build artifacts or partner-facing examples.
3. Define data retention, deletion, backup, incident notification and return/portability obligations in the relevant agreement.
4. For AI-assisted work, log the relevant provider/model identity and version, governing terms, prompts or references where lawful, input permissions, generated output, human review and release decision.
5. Do not guarantee that AI-generated work is unique, non-infringing, exclusive, or commercially cleared unless a qualified review and a signed agreement support that promise.
6. Do not submit confidential, personal, copyrighted or third-party restricted material to an external model/provider unless the submitter has the necessary rights and the provider's terms permit that use.
7. Respect user rights in their inputs and outputs. The ecosystem must not claim ownership of customer data or generated deliverables solely because its software processed them.

## 12. Commercial agreement minimum schedule

Every negotiated license, OEM, integration, commissioned-development, content, reseller or hosted-service agreement should identify the following items in plain language:

| Field | Required content |
|---|---|
| Parties | Correct legal names, addresses, registration details where applicable, and signatory authority. |
| Licensed material | Project, repository, release/tag/commit, exact files/assets, exclusions and third-party components. |
| Rights grant | Exclusive/non-exclusive; source/object; use, copy, modify, distribute, perform, display, sublicense, host or embed; fields of use. |
| Territory and term | Countries/regions, start date, duration, renewal, expiry and post-termination transition. |
| Commercial terms | Fees, royalties, reporting, audit scope, taxes, payment schedule and currency. |
| Ownership | Existing IP, new IP, improvements, feedback, deliverables, source files and assignment/license treatment. |
| Distribution | Channels, user/device/tenant limits, bundling, downstream notices, support and update obligations. |
| Brand | Approved names, logos, attribution, review procedure, co-branding limits and no-endorsement statement. |
| Confidentiality and data | Confidential information, permitted use, security controls, data roles, retention and deletion. |
| Support and security | Supported versions, service levels if any, vulnerability reporting, patch commitments and incident handling. |
| Warranties and liability | Express warranties, exclusions, indemnities and negotiated liability limits, reviewed by counsel. |
| Compliance | Applicable law, third-party terms, export/sanctions/privacy requirements where relevant, and audit evidence. |
| Termination | Breach and cure, insolvency, convenience if agreed, effects on existing customers, continued open-source rights and return/deletion. |
| Disputes | Governing law, venue or arbitration mechanism selected by the actual parties after legal review. |
| Signatures | Authorized representatives, dates, and an attached order form/SOW where applicable. |

No governing law, court, arbitration seat, fee, royalty, exclusivity, ownership transfer or service level is selected by this standard. Those are deal-specific decisions.

## 13. Approval and release workflow

Use this workflow before any new license, partner release, OEM bundle, commercial distribution, or material public claim:

1. **Classify:** identify the project, materials, proposed use, distribution channel and partner.
2. **Trace rights:** confirm the rights holder, source repository, current license, third-party notices and contributor permissions.
3. **Check compatibility:** verify the proposed combination and downstream terms against every relevant license and asset permission.
4. **Choose the model:** select source, binary, hosted, OEM, content, research, support or commissioned-work terms.
5. **Review risk:** evaluate security, data, AI/provider, brand, operational and liability questions appropriate to the deal.
6. **Approve:** obtain written approval from the authorized project rights holder and any other required asset owners.
7. **Sign:** execute the relevant license, SOW, DPA, NDA, brand permission or content release before granting restricted access or distribution.
8. **Prepare release:** include licenses, notices, SBOM/assets register, version/commit, change notices and customer-facing terms.
9. **Verify:** test the package, notice placement, license metadata and distribution boundary.
10. **Maintain:** track renewals, changes in upstream licenses, security obligations, partner support and termination/exit duties.

A release must be blocked when a required permission or license is missing, conflicting, or not verifiable. Escalate unresolved questions to the rights holder and legal reviewer.

## 14. Roles and decision rights

| Role | Responsibility |
|---|---|
| Rights holder | Grants licenses and permissions for material they own or are authorized to control. |
| Project maintainer | Maintains repository license notices, contribution controls, provenance and technical release integrity; does not grant rights beyond their authority. |
| Ecosystem steward | Maintains this standard, portfolio register, common templates and cross-project coordination; does not automatically own project IP. |
| Release owner | Verifies package contents, dependency notices, version and distribution conditions. |
| Partner owner | Manages business scope, partner communication, commercial approvals and contract records. |
| Legal reviewer | Reviews material legal risks, rights chain, contract language and applicable law. |
| Security/data owner | Reviews credentials, data flows, processing, vulnerabilities and operational access. |

For a cross-project bundle, every affected project rights holder must approve the inclusion and any separate permissions required. Approval by one maintainer or by the DAK integration host is not sufficient to license another project's protected or restricted material.

## 15. Records, audits and change control

Maintain the following durable records in the relevant repository or approved private records system:

- license and notice inventory, including non-standard filenames such as DIND's `LICENSE.rpr`;
- contributor and third-party rights evidence;
- source-portfolio origin, pinned commit and synchronization receipt;
- release SBOM and asset manifest;
- signed agreements and approval records (do not publish confidential contracts);
- partner, service, security and data-processing scope;
- exceptions, expiry dates, remediation actions and review owners.

Review the project register on every material release and at least annually. Review sooner when a license changes, a repository is transferred, a new asset or model provider is introduced, a commercial deal is proposed, or a rights complaint is received.

Change this standard through a reviewed pull request. Version and date each adopted revision. A change to this standard does not retroactively amend a published license or an executed contract.

## 16. Exceptions, disputes and escalation

No exception may waive a third party's rights or an existing public license obligation. A temporary project exception must state the affected material, reason, duration, approver, compensating controls and remediation date.

For a copyright, license, brand or data complaint:

1. preserve the relevant repository state, release and notices;
2. identify the exact file, asset, version and distribution;
3. pause further distribution of the disputed material where reasonably necessary and lawful;
4. notify the responsible rights holder and legal reviewer;
5. document the decision, remediation and downstream communication.

Do not publicly accuse a contributor or partner of infringement before reviewing the evidence. Do not remove required attribution or provenance while resolving the issue.

## 17. Adoption plan

This PR proposes the following adoption sequence:

- **Stage A — Review:** project maintainers and rights holders review the project register, the license hierarchy and special safeguards.
- **Stage B — Project adoption:** each repository records adoption in its governance or licensing documentation; a project may adopt only the parts within its authority.
- **Stage C — Repository alignment:** reconcile local licensing guides, contribution instructions, release templates and third-party notices with the approved standard.
- **Stage D — Release enforcement:** apply the release checklist to new versions and cross-project distributions.
- **Stage E — Periodic audit:** verify the register and partner records at least annually.

**Known documentation reconciliation:** DIND's tracked `LICENSE.rpr` explicitly declares `SPDX-License-Identifier: Apache-2.0`. Any project-specific guidance that says DIND has no license file or grants no reuse rights must be corrected so that it does not contradict the Apache-2.0 terms governing covered DIND material.

## 18. Approval record

This section is completed only when the relevant authorized representatives approve adoption. A GitHub merge records repository governance approval; it is not a substitute for signatures required by a separate commercial contract.

| Project | Authorized reviewer / rights holder | Decision | Date / reference |
|---|---|---|---|
| Pytyliki | To be recorded | Pending | — |
| Reaper | To be recorded | Pending | — |
| OPlague | To be recorded | Pending | — |
| VentuSample | To be recorded | Pending | — |
| DAK | To be recorded | Pending | — |
| Kaskad | To be recorded | Pending | — |
| SAM | To be recorded | Pending | — |
| Kungen | To be recorded | Pending | — |
| Potreby | To be recorded | Pending | — |
| DIND | To be recorded | Pending | — |

---

**End of UTKA-IPPS-001, version 1.0 (proposed).**
