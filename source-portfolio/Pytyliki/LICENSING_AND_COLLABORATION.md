# Pytyliki — Licensing, Distribution & Collaboration Framework

**Document status:** Supplementary policy guide — existing open-source license remains controlling  
**Project:** Pytyliki  
**Repository:** https://github.com/Ivan-VHS/Pytyliki  
**Prepared:** 27 December 2026

> **Important.** This document is a project policy and deal framework, not a substitute for the exact license text, a signed commercial agreement, or advice from a qualified lawyer. Before execution, the rights holder must verify ownership, contributor rights, third-party notices, and the identity and authority of every contracting party. No trademark, endorsement, service-level commitment, or warranty is created unless expressly stated in a separate signed agreement.

## 0. Project scope

Native C11 host-inspection workstation, bounded measurement tools, Embedded C workflows, reports, and desktop Workbench.

## 1. Current license position

The repository contains a root `LICENSE` file identified as the MIT License. The MIT text is the controlling license for material that is part of the licensed Work. This document is a practical distribution and partnership guide; it does not replace, narrow, or add conditions to the MIT grant.

For MIT-covered material, users may use, copy, modify, merge, publish, distribute, sublicense, and sell copies, subject to preserving the copyright and permission notice. The software is supplied without warranty as stated in the root `LICENSE`. Do not represent a commercial agreement as a prerequisite to permissions already granted by MIT.

## 2. Distribution models

The following models describe the ways the project may be distributed. They must be read consistently with the current root `LICENSE` and file-level notices.

For material covered by the repository's existing MIT license, the first four models are already available to the extent that license permits them. No separate commercial approval or fee may be imposed as an extra condition on rights already granted.

| Model | Treatment |

| **Source distribution** | Permitted for covered material under the existing license, with its required notices and conditions. |
| **Binary / package distribution** | Permitted for covered material under the existing license; preserve required license and notice files. |
| **Modified forks / derivatives** | Permitted for covered material under the existing license; mark changes and preserve required notices. |
| **Internal enterprise use** | Permitted for covered material under the existing license; support and service commitments are separate. |
| **Commercial / OEM / embedded** | Use and redistribution of covered material are governed by the existing license. A separate contract may cover services, support, branding or separately owned materials, but may not narrow existing license rights. |
| **Hosted service / SaaS** | The existing license governs the covered code; hosted-service operations, customer data and service levels require separate terms. |
| **Content, media and other assets** | Review each asset's notice and provenance. Code licensing must not be assumed to clear separate third-party assets, names, marks, media or data. |
| **Resale / white-label / sublicensing** | Only to the extent the existing license permits it for covered material. Branding, trademarks, support and separately licensed assets require separate written permission. |

## 3. Collaboration models

The project may work with contributors and organizations through these models:

1. **Community contribution:** issues, discussions, pull requests, tests, documentation and translations under the repository's published contribution rules and applicable license. Before accepting special or separately licensed material, obtain a written contribution license or other clear permission.
2. **Paid development:** a statement of work defining scope, acceptance criteria, delivery dates, fees, ownership of newly created work, treatment of pre-existing IP, confidentiality and maintenance.
3. **Integration partnership:** documented API/ABI or file-format contract, compatibility responsibilities, release coordination, security contacts and attribution.
4. **OEM / platform partnership:** scope of embedding, distribution channels, minimum supported versions, branding, update duties, support boundaries and commercial terms.
5. **Research / educational partnership:** project scope, authorship, citation, data provenance, publication review, confidentiality and permitted reuse.
6. **Sponsorship / grants:** funding purpose, reporting, acknowledgement, independence of technical decisions and whether any deliverable or license is included.
7. **Support / consulting:** response hours, supported versions, exclusions, escalation, service levels and fees.

## 3. Pytyliki-specific boundaries

- A host-inspection result describes the tested host and run; it is not a certification, benchmark guarantee, or hardware compatibility warranty.
- Embedded MMIO/DMA examples and software-only models must not be marketed as a physical programmer, driver, or certified hardware-control product unless a separately documented implementation actually provides that capability.
- Reports and measurements produced by users remain subject to the user's data rights and the applicable rights in any inputs. Do not claim ownership of customer machine data merely because the tool emitted a report.
- Toolchain integrations must retain notices for separately licensed compilers, SDKs, and dependencies.

## 4. Contribution and intellectual-property rules

- A contributor must submit only work they created or are authorized to contribute.
- Contributions must disclose third-party code, assets, datasets, model outputs, fonts, SDKs or other restricted material and include the relevant license/permission evidence.
- A pull request is not a promise that the contribution will be accepted, merged, maintained, or released on a particular date.
- If the project needs rights beyond the existing repository license (for example, relicensing, proprietary bundling or a separate commercial edition), the maintainer must obtain an explicit written assignment or contributor license agreement from the actual rights holder. Do not infer assignment from a pull request.
- No contributor grants rights in a third party's work merely by submitting it.

## 5. Third-party materials and dependency compliance

Every release should maintain a dependency and asset inventory containing, where applicable: component/asset name, version, source, copyright owner, license identifier or permission reference, required notices, modification status, and redistribution constraints. Preserve upstream notices. Do not bundle or redistribute material whose terms do not permit the intended channel.

For AI- or media-related workflows, record source prompts/references, provider and model terms, dataset provenance, output-review status, and the party responsible for commercial clearance.

## 6. Commercial agreement schedule

Any negotiated commercial arrangement should be documented in a separate signed order form or license agreement containing at least:

- **Rights holder / licensor:** legal name, registration details (if applicable), address, signatory authority and contact.
- **Licensee / partner:** legal name, registration details (if applicable), address and signatory authority.
- **Licensed materials:** exact repository, release/tag/commit, directories, assets and excluded third-party materials.
- **Grant:** exclusive or non-exclusive; revocable or perpetual; source/object; modification; sublicensing; distribution channels; field of use.
- **Territory and term:** geographic scope, start date, duration, renewal and termination.
- **Commercials:** one-time fee, royalty, reporting, taxes, payment terms or expressly royalty-free status.
- **Attribution and branding:** notices, marks, approval process and no-endorsement language.
- **Support and security:** supported versions, response times, vulnerability handling, data protection and incident notice.
- **Warranties and liability:** expressly negotiated scope, exclusions and liability limits.
- **Governing law and dispute resolution:** selected by the parties after legal review; no jurisdiction is selected by this framework.
- **Signatures:** authorized representatives and date.

For projects with an existing MIT or Apache-2.0 license, the signed agreement must clearly distinguish optional services or separately licensed materials from code rights already granted to everyone under that open-source license. It must not purport to revoke or narrow those existing permissions.

## 7. No implied rights; changes

Except for permissions expressly granted by the controlling license or a separate signed agreement, no rights are granted by implication, estoppel, project visibility, issue discussion, sponsorship, or access to a repository. Any change to licensing policy must be made by an authorized rights holder and recorded in the repository with a clear effective date. Third-party rights and prior license grants remain unaffected.

## 8. Acceptance / signature block for a separate deal

This block is for a separately negotiated agreement only. Do not treat the publication of this framework or a GitHub contribution as acceptance.

| Role | Legal name and signature | Date |
|---|---|---|
| Rights holder / licensor | ______________________________ | __________ |
| Licensee / partner | ______________________________ | __________ |

**Deal reference / statement of work:** ______________________________________

---

*Prepared as a repository-specific policy framework. Legal review and confirmation of chain of title are required before this document is used as an executed contract.*