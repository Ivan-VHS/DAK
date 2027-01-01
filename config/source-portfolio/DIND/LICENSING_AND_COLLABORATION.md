# DIND — Licensing, Distribution & Collaboration Framework

**Document status:** Draft permission and commercial-license framework — no rights granted  
**Project:** DIND  
**Repository:** https://github.com/Ivan-VHS/DIND  
**Prepared:** 27 December 2026

> **Important.** This document is a project policy and deal framework, not a substitute for the exact license text, a signed commercial agreement, or advice from a qualified lawyer. Before execution, the rights holder must verify ownership, contributor rights, third-party notices, and the identity and authority of every contracting party. No trademark, endorsement, service-level commitment, or warranty is created unless expressly stated in a separate signed agreement.

## 0. Project scope

Reaper-native AI production control plane for animation, anime, cartoons and films, including deterministic production plans, provider workflows and host-adapter interfaces.

## 1. Current license position

The current repository has no general open-source license grant. No root `LICENSE` file was found on the inspected default branch.

Accordingly, public visibility is not permission to use, copy, modify, publish, redistribute, sublicense, commercially exploit, or create derivative works from original repository content. Copyright and other rights remain with their respective rights holders. Third-party components remain governed by their own licenses.

**This document is a proposed agreement framework only. It does not itself grant any permission.** A license becomes effective only through a separate written agreement identifying the rights holder, licensee, exact materials and version, permitted use, territory, term, fees (if any), and signatures of authorized parties.

## 2. Distribution models

The following models describe the ways the project may be distributed. They must be read consistently with the current root `LICENSE` and file-level notices.

| Model | Proposed permission |

| **Source distribution** | Only to named recipients under a signed source-access license and confidentiality/security terms. |
| **Binary / package distribution** | Only under a signed binary distribution license defining platforms, versions, territory and support. |
| **Modified forks / derivatives** | No permission unless the written license expressly authorizes modifications and derivative works. |
| **Internal enterprise use** | Named legal entity, affiliates, users, installations and audit limits must be listed in the agreement. |
| **Commercial / OEM / embedded** | Separate signed commercial license required, including field-of-use, device, volume, branding and fees. |
| **Hosted service / SaaS** | Separate hosted-service license required, covering tenant scope, data processing, security, availability and exit. |
| **Content, media and other assets** | Review each asset's notice and provenance. Code licensing must not be assumed to clear separate third-party assets, names, marks, media or data. |
| **Resale / white-label / sublicensing** | Only where expressly granted in a signed agreement; downstream terms and sublicensing chain must be defined. |

## 3. Collaboration models

The project may work with contributors and organizations through these models:

1. **Community contribution:** issues, discussions, pull requests, tests, documentation and translations under the repository's published contribution rules and applicable license. Before accepting special or separately licensed material, obtain a written contribution license or other clear permission.
2. **Paid development:** a statement of work defining scope, acceptance criteria, delivery dates, fees, ownership of newly created work, treatment of pre-existing IP, confidentiality and maintenance.
3. **Integration partnership:** documented API/ABI or file-format contract, compatibility responsibilities, release coordination, security contacts and attribution.
4. **OEM / platform partnership:** scope of embedding, distribution channels, minimum supported versions, branding, update duties, support boundaries and commercial terms.
5. **Research / educational partnership:** project scope, authorship, citation, data provenance, publication review, confidentiality and permitted reuse.
6. **Sponsorship / grants:** funding purpose, reporting, acknowledgement, independence of technical decisions and whether any deliverable or license is included.
7. **Support / consulting:** response hours, supported versions, exclusions, escalation, service levels and fees.

## 3. DIND-specific boundaries

- The Reaper module creates deterministic work orders and plans. A plan is not a rendered film, animation, sound mix, or completed master. Execution depends on separately configured and approved host adapters and services.
- External model weights, datasets, provider APIs, generated assets, stock media, fonts, music, voice recordings and other production inputs retain their own license terms.
- Each production agreement must state who supplies the prompts and references, who approves generation, who owns or licenses the resulting deliverables, whether outputs may be used commercially, and how model/provider restrictions are handled.
- Do not guarantee uniqueness, non-infringement, continuity, or commercial clearance of AI-generated output without a documented review and an express contractual allocation of responsibility.
- No third-party model weights or completed media deliverables are represented as bundled merely because orchestration code references a provider.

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