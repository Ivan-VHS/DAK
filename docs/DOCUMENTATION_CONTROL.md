# DAK documentation control

**Scope:** documentation in the DAK repository for the Duck operating-system product, its technical contracts and cross-links.

This policy governs information quality; it does not define product behavior. Implementation claims must be supported by current source, schemas, tests or reproducible CI evidence.

## Product and repository identity

- **Product name:** `Duck` — use this exact name in user-facing prose, headings and navigation when referring to the operating system.
- **Repository name:** `DAK` — use it for the GitHub repository, source checkout, repository URL and contribution workflow.
- **Compatibility identifiers:** preserve existing `DAK`, `dak` and `dakos` names in paths, symbols, schemas, package IDs, ABI fields, build targets and serialized records until a separately versioned migration has updated every consumer.
- Do not use `DAK` or `DAKOS` as the user-facing operating-system name. Do not rename machine-facing identifiers as a side effect of an editorial correction.

## Publication gates

| Rule | Requirement | Evidence of compliance |
|---|---|---|
| Evidence before claims | Distinguish source code, contract, prototype and proposal. | Link to source files, schemas, tests or CI runs. |
| Explicit maturity | Use `implemented`, `partial`, `specified`, `planned` and `verified` consistently. | State the layer at which a capability works. |
| Topic ownership | Every document belongs to one primary subject cluster. | Listed in the documentation map and relevant topic hub. |
| Navigation depth | Important pages stay within three to four clicks of the root README. | Root entry → documentation index → topic hub → detail page. |
| No orphan pages | Important pages have at least two contextual incoming links. | Root/index or cluster hub plus a relevant neighbouring specification. |
| Descriptive links | Link text identifies its destination and purpose. | No vague “here” anchors or keyword stuffing. |
| Canonical paths | Use relative links inside the DAK repository and canonical HTTPS links across repositories. | No machine-specific paths or duplicate local copies. |
| Consistent terminology | README, topic hubs, schemas, code and tests agree on names and status. | Update dependent pages in the same change. |
| Lifecycle maintenance | Update indexes when adding, renaming or removing documents. | Broken-link and stale-reference review. |
| Accessibility | Keep heading order, link labels and navigation understandable on narrow screens and with assistive technology. | Keyboard and text-only review. |
| Honest measurement | Do not claim GitHub Markdown telemetry or invented usage analytics. | Only report measurements from an available, privacy-respecting published surface. |

## Maturity vocabulary

- **Implemented:** behavior exists in source at the stated layer.
- **Partial:** a bounded subset works; the complete system capability does not.
- **Specified:** contract or design exists, but runtime enforcement is absent.
- **Planned:** implementation is not present.
- **Verified:** repeatable tests or platform evidence demonstrate the stated behavior.

A working browser control does not prove a kernel service, native process boundary, driver, compositor or hardware integration.

## Change checklist

Before merging documentation changes:

1. Check the current source and tests; remove claims made obsolete by implementation changes.
2. Add the page to its topic hub and the central [information architecture](INFORMATION_ARCHITECTURE.md).
3. Add meaningful links from the root entry or the nearest relevant specification.
4. Run the Markdown quality diagnostic and repository validation workflows where applicable.
5. Preserve existing author, contributor, trademark and third-party license notices.

See the [Duck documentation index](README.md) and [project overview](clusters/project-overview.md) for current navigation.

## Compression without semantic loss

Follow [Documentation Compression and Integrity Standard](DOCUMENTATION_COMPRESSION_STANDARD.md). Remove repeated wording and navigation noise only after mapping the facts in the original page. Preserve exact identifiers, syntax, defaults, units, limits, prerequisites, ordering, side effects, error behavior, rollback, safety boundaries and evidence qualifiers. Keep one canonical definition per topic; summaries and indexes link to the owner page.

For every documentation change:
- [ ] Check claims against the owning source, build configuration, schema, test or CI evidence.
- [ ] Retain all unique inputs, outputs, edge cases, warnings, failure paths and recovery instructions.
- [ ] Keep implemented, partial, specified, planned, simulated and verified states distinct.
- [ ] Check commands, relative paths, anchors, examples, locale parity and the complete diff.
- [ ] Update the topic hub and documentation index when a page is added, renamed or removed.


### Repository-specific details that must not be compressed away

Preserve boot-stage evidence, kernel/host separation, privilege and capability gates, package formats, rollback and recovery procedures, exact target/platform limits and the Duck product-name rule.
