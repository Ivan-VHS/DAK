# Duck OneCore — unified catalogue federation v1

## Product decision

Duck exposes exactly one top-level system application entry: **Duck OneCore**. Round-numbered and symbolic-count inventories are nested under that one entry instead of appearing as competing application, subsystem or product lists.

The machine-readable contract is \`system/onecore/catalogs.v1.json\`. The native Mora window loads that manifest into a searchable tree. The Reaper contract at \`DAK/system/onecore.rpr\` exposes the same schema, path and root-entry count.

## Shape

- One root entry: \`dak.onecore\`.
- Seven nested catalogue groups.
- Sixteen registered source catalogues.
- Ten existing System Center work surfaces remain as child domains inside the same native application.

The catalogue count is a count of registered source descriptors, not a sum of all the quantities described by those descriptors.

## Preserved source inventories

| Family | Declared quantity | Ownership and maturity |
|---|---:|---|
| Mora innovations | 10 | Native Mora Innovation Hub; concept-level implementation boundaries remain explicit. |
| Mora desktop M1–M10 | 10 | Delivery roadmap, not ten shipped products. |
| Kernel subsystem map | 55 | Canonical kernel ownership and dependency map; runtime readiness is evaluated by the native lifecycle registry. |
| System Surface | 130 | OS surface inventory; state primitives and providers have separate maturity. |
| Gaming Policy | 66 | DAK Reaper policy; it validates/plans, it does not silently apply privileged tuning. |
| Gaming Experience | 133 | Product and acceptance catalogue; not 133 completed runtime features. |
| Architecture Consolidation | 100 | Assessment ledger; a disposition is not a passing verification. |
| Production Readiness | 222 | Evidence ledger with separate OS and application profiles. |
| DAK system-program policy | 563 | DAK-owned policy entry points; native provider execution is separate. |
| Pytyliki native system tools | 563 | Separate Pytyliki-owned catalogue; it is not the DAK policy set. |
| Portfolio program map | 1,000 | Adoption map only; DAK does not take ownership of the source projects. |
| Expanded DAK system-program registry | 4,563 | Reaper admission/catalogue surface; does not imply 4,563 running binaries. |
| System-program delivery target | 56,783 | Target only. The source snapshot reports zero linked and zero installed programs. |
| OS component inventory | 1,853 | Cross-layer inventory; entries route to kernel, service, desktop, application or tool owners. |
| Reaper function architecture | 666 | External canonical registry owned by Ivan-VHS/Reaper. DAK references, but does not copy or redefine it. |
| UI/UX Codex | 666 | Portfolio standard with per-surface implementation verification. The \`40026\` label is a document version, not the count. |

The two 563 inventories stay separate because their ownership and semantics differ: DAK's Reaper admission policy is not the Pytyliki native-tool implementation catalogue. The 666 Reaper function contracts also remain in the Reaper repository.

## Counting and maturity rules

1. Exactly one root entry is exposed to Mora and the native application catalogue.
2. Nested catalogues preserve their stable IDs, counts, owners, canonical source paths, related sources and maturity labels.
3. Counts are non-additive. Two source inventories may overlap, describe a target, or represent different abstraction layers.
4. A target count, checklist row, policy declaration, parser fixture or documentation entry is not a completed executable feature.
5. A catalogue source is opened only after repository-relative path validation and canonical containment checks. External sources use HTTPS GitHub links and require an explicit user action.
6. Unknown schemas, duplicate IDs, path traversal, symlink escapes, invalid counts and unsafe external URLs fail closed.
7. Existing functional domains remain available inside OneCore; consolidation changes discovery and ownership mapping, not the kernel ABI or capability model.

## Native implementation

- \`desktop-native/src/onecore_catalog.{hpp,cpp}\` loads, validates and exposes the catalogue snapshot.
- \`desktop-native/src/system_center.cpp\` provides the single OneCore root tab, nested catalogue tree, search, source status and explicit source opening.
- \`desktop-native/tests/test_onecore_catalog.cpp\` covers root cardinality, source presence, owner boundaries, duplicate identifiers and unsafe paths.
- \`desktop-native/tests/test_application_catalog.cpp\` checks that the System Center manifest exposes one root with the existing ten operational domains nested inside.
- CMake registers \`native-onecore-catalog-federation\` as a dedicated test.

## Explicit non-claims

This federation does not merge externally owned code, execute imported Reaper policies, grant capabilities, install packages, switch kernel schedulers, modify hardware settings, or promote incomplete features to READY. It makes the catalogue surface singular and auditable while the underlying implementation remains owned and verified by its actual subsystem or repository.
