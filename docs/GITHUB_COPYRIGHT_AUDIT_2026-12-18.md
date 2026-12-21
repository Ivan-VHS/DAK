# GitHub copyright and provenance audit — Ivan-VHS

**Date:** 2026-12-18  
**Scope:** the 10 repositories visible to the connected GitHub account, current default branch `main` at audit start. All ten recursive Git trees were returned without GitHub's `truncated` flag.

## Executive result

Two repositories contained externally authored media/source which this requested cleanup replaces rather than relying only on third-party licenses:

1. **DAK:** copied Limine protocol headers (0BSD) and a Beelzebub downstream patch. The Beelzebub upstream LICENSE at the patch's recorded base is GPL-3.0. This PR removes both header copies and the Beelzebub patch, replaces the full header with a reduced, explicitly attributed 0BSD-compatible ABI declaration, and records that the Limine bootloader binary remains an explicit build-time dependency.
2. **Kungen:** eight externally hosted Wikimedia Commons photographs were embedded in the live visual-atlas document. Their credits/licenses were recorded (CC BY-SA 4.0, CC BY-SA 2.5 Colombia, CC0 1.0); these were not established as infringements. This PR replaces them with Kungen-authored SVG diagrams and keeps the former credit ledger as an archival provenance record.

The other eight repositories had no obvious externally copied source/assets in the tracked-path inventory. Internal snapshots or ports between repositories under the same `Ivan-VHS` owner were retained with their existing project notices.

## Repository matrix

| Repository | Root license/status | Provenance review |
|---|---|---|
| Pytyliki | MIT | Reaper frontend vendor snapshot and Kaskad K3 port are internal sibling-project integrations; Apache-2.0 LICENSE/NOTICE files and source references are retained. |
| Reaper | Apache-2.0 | No obvious third-party vendor/source or externally hosted image/audio payload found in tracked-path inventory. |
| OPlague | Apache-2.0 | No obvious third-party vendor/source or external media payload found in tracked-path inventory. |
| VentuSample | Apache-2.0 | No obvious third-party vendor/source or external media payload found in tracked-path inventory. |
| DAK | No general reuse license for original repository content | Full Limine header copies and GPL-3.0-targeted Beelzebub patch removed; the reduced protocol ABI subset remains explicitly attributed under 0BSD, and the Limine bootloader binary remains an external build-time dependency. Internal submodules/snapshots retained. |
| Kaskad | Apache-2.0 | `docs/ATTRIBUTION_AND_RIGHTS.md` distinguishes original research materials from cited external works; no obvious third-party vendored source/media path found. |
| Ynifed | MIT | No obvious third-party vendor/source or external media payload found in tracked-path inventory. |
| MEMENTO | Apache-2.0 | No obvious third-party vendor/source or external media payload found in tracked-path inventory. |
| SAM | Apache-2.0 | Kaskad/Pytyliki/Reaper license files are internal project provenance; no obvious outside vendor tree found. |
| Kungen | Apache-2.0 | External Wikimedia image embeds removed from current visual atlas; replaced with original local vector diagrams. Attribution retained in archive. |

## Rules applied

- A file is not considered “foreign” merely because it is licensed differently: cross-repository work owned by the same project owner is internal material, and third-party dependencies may be lawful when their terms are followed.
- A permissive license does not make an external work “ours”; original authorship and copyright remain with the original contributors.
- External source patches are treated more conservatively than ordinary API references; derivative patch material is removed when the upstream terms create an unresolved redistribution boundary.
- Root licenses are not silently changed. DAK's proprietary/no-general-reuse status is preserved.

## Scope limitations

This is a current-tree provenance audit of 10 account-visible repositories. It is not a legal opinion, trademark clearance, model/person-rights clearance, exhaustive binary/media or similarity scan, license compatibility analysis of every transitive package, or a review of every historical branch and commit. Build dependencies, GitHub Actions, remote package registries and the retained Limine binary remain separately identified dependency surfaces. Unknown provenance requires author/owner confirmation rather than an automatic accusation.

## Follow-up gate

Before merging each PR, inspect its file diff and let repository CI complete. Do not merge while a workflow is pending or failing. A passing build verifies engineering behavior, not legal ownership.
