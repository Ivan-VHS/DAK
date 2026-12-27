# Documentation control

**Scope:** OPlague README family, operator guidance, schemas, screenshots, diagrams and system-integration documentation.

## Acceptance gates

| Gate | Requirement | Evidence |
|---|---|---|
| Evidence | Claims link to source, tests, schemas or CI | Code/test/CI references |
| Maturity | Separate implemented, partial, simulated and planned features | Feature matrix |
| Safety | Read-only inspection remains distinct from explicitly reversible system actions | Source and tests |
| Data bounds | Document file/archive sizes, parser limits and supported formats | Parser code and schemas |
| Trust | Hashes and hardware IDs are not described as authenticity or safety proof | Wording review |
| Privacy | No private identifiers, serials or user-local paths in examples | Fixture/diff review |
| Visual provenance | Screenshot means real application capture; diagram means illustration | Asset review and captions |
| Adaptive rendering | Light/dark hero pair shares dimensions and fallback text is meaningful | SVG assets and picture block |
| Commands | Launch, test and CLI examples match the current tree | Python modules and tests |
| Localization | All four languages retain equivalent safety scope and commands | README comparison |
| Navigation | Important documents appear in the index and information map | Documentation map |
| Review | Links, Mermaid, images and git diff --check are checked | CI/local validation |

## Maturity vocabulary

- **Implemented:** behavior exists in source.
- **Partial:** only a subset is implemented.
- **Simulated / advisory:** a model or recommendation, not a system action or certification.
- **Planned:** design intent without an available implementation.
- **Verified:** a named check passed on a stated revision/environment.

## Publication checklist

Update the feature matrix and owning technical contract when behavior changes. Do not convert a candidate match, hash, heuristic or passing test into a broad safety claim. Preserve the distinction between package inspection and the separate gaming power-plan session.

## Compression without semantic loss

Follow [Documentation Compression and Integrity Standard](DOCUMENTATION_COMPRESSION_STANDARD.md). Remove repeated wording and navigation noise only after mapping the facts in the original page. Preserve exact identifiers, syntax, defaults, units, limits, prerequisites, ordering, side effects, error behavior, rollback, safety boundaries and evidence qualifiers. Keep one canonical definition per topic; summaries and indexes link to the owner page.

For every documentation change:
- [ ] Check claims against the owning source, build configuration, schema, test or CI evidence.
- [ ] Retain all unique inputs, outputs, edge cases, warnings, failure paths and recovery instructions.
- [ ] Keep implemented, partial, specified, planned, simulated and verified states distinct.
- [ ] Check commands, relative paths, anchors, examples, locale parity and the complete diff.
- [ ] Update the topic hub and documentation index when a page is added, renamed or removed.


### Repository-specific details that must not be compressed away

Preserve parser and archive limits, trust levels, read-only versus explicitly reversible actions, privacy constraints, signature/authenticity distinctions and physical-device authorization boundaries.
