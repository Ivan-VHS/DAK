# DAK documentation control

**Scope:** documentation in the DAK repository for the Duck operating-system product, its technical contracts and cross-links.

This document defines the local publication gate. The canonical shared vocabulary and the broader README rules live in [Unified Documentation and Semantics Standard](UNIFIED_DOCUMENTATION_STANDARD.md).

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

## The 50-point README checklist

### Identity and first screen (1–10)
1. Begin with the exact project/repository name and a concise technical positioning statement.
2. Provide a compact specification table with version/stage, stability, license, supported platform and stack.
3. Record significant name, API and architecture transitions in the history section.
4. Put a version- and environment-captioned architecture diagram or real screenshot near the top.
5. State purpose, guarantees and responsibility boundaries within the opening paragraphs.
6. Quantify achievements only with reproducible evidence.
7. List related repositories and show their actual dependency/interface boundaries.
8. Add a contents list when the README is long or multi-subsystem.
9. Keep detailed release chronology out of the introduction.
10. Use a consistent technical tone and avoid unsupported marketing claims.

### Chronology and releases (11–20)
11. Group documented evolution into verifiable milestones.
12. Preserve material pauses, stack changes and rewrites when evidence exists.
13. Link releases to dated tags and revisions; do not invent missing milestones.
14. Distinguish stable, nightly, experimental and archived artifacts only when they exist.
15. Explain compatibility retained or replaced across versions.
16. State branch support lifecycle only when it is maintained.
17. Keep release chronology separate from API reference material.
18. Use explicit version tables for release and compatibility matrices.
19. Remove completed, cancelled or stale plans from current status summaries.
20. Connect architecture milestones to tags, specifications, migration scripts or CI evidence.

### Architecture and contracts (21–30)
21. Document cross-cutting engineering principles in a dedicated architecture section.
22. Explain why a design was selected, its trade-offs and rejected alternatives.
23. Prefer short, precise paragraphs and structured details.
24. Balance prose, tables, diagrams and self-contained code examples.
25. Keep protocol internals and long specifications under `docs/`, linked from README.
26. Separate normative contracts, current implementation and experiments.
27. Keep terminology and section structure synchronized across languages.
28. Use distinct names for modules, packages, services, processes and interfaces.
29. Make every section answer a defined engineering question.
30. Preserve both onboarding speed and sufficient architectural depth.

### Breaking changes and limitations (31–40)
31. Disclose known defects, architectural limits, performance bottlenecks and breaking changes.
32. Highlight changes that risk compatibility, permissions or user data.
33. Explain the reason for each significant compatibility break.
34. Separate repository limitations from OS, compiler and external dependency limits.
35. Compare alternatives only through measurable or architectural properties.
36. List unsupported platforms, CPU architectures and workloads.
37. Provide migration steps and safe workarounds where relevant.
38. Review and retire obsolete limitations when fixes are verified.
39. Keep detailed bug tracking in the issue tracker rather than README.
40. Remove ambiguity around concurrency, memory ownership, privilege and network effects.

### Sources, verification and maintenance (41–50)
41. Supply reproducible methodology, environment and artifacts for performance claims.
42. Separate API, architecture, examples, RFC/design docs and external standards.
43. Check internal and external links before releases.
44. Name standards, specifications and algorithms with exact versions.
45. State audits/certifications only with scope, date and source evidence.
46. Document issue reporting, contribution steps and security disclosure path.
47. Link to the actual LICENSE, CONTRIBUTING and code-of-conduct files when present; state clearly when absent.
48. Attribute external libraries, algorithms and third-party materials with their licenses.
49. Update README with CLI, configuration, API, contract or build changes in the same change.
50. Test all onboarding commands from a clean environment.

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
