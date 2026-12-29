# OPL Language Evolution Roadmap

**Principle:** grow the language by verified domain capabilities, not by adding general-purpose scripting features.

| Stage | Capability | Exit evidence |
|---|---|---|
| 0 — OPL v1 foundation | Lexer, grammar, AST, diagnostics, typed IR, bounded runtime, CLI and JSON/INI/INF/UDRV/PE/DLL inspection | End-to-end fixtures, type/path/resource tests, CI and versioned language reference |
| 1 — PE structural semantics | DLL dependency graph, delay-load metadata, relocation and resource-directory inspection; v1 already reads static imports/exports | Synthetic PE fixtures, malformed-directory fuzz corpus, deterministic graph tests |
| 2 — Driver package semantics | INF section/model/service metadata, catalog references, architecture/OS decoration analysis, UDRV package graph | Golden INF/UDRV fixtures and explicit evidence provenance |
| 3 — Configuration language | Versioned OPL profile imports, config-schema declarations, typed configuration diffs and migrations as pure plans | Schema conformance tests; no host configuration writes |
| 4 — Analysis modules | Reusable, versioned, capability-limited OPL modules and standard library namespaces | Module resolution is workspace-confined and deterministic; no dynamic host-code loading |
| 5 — Tooling | Formatter, source map, diagnostics JSON, editor support and language-server protocol | Parser/formatter round-trip suite and editor integration tests |
| 6 — Native backend | Rust/Pytyliki implementation of the stable OPL IR and inspection adapters | Cross-backend conformance suite against the reference semantics |

## Delivery schedule

The following is an engineering sequence, not a promise of calendar delivery. A stage advances only after its exit evidence is green on the supported operating systems.

| Window | Release | Deliverables | Gate |
|---|---|---|---|
| Week 0 — current branch | v1.0 foundation | Source language, parser, compiler, typed IR, read-only runtime, JSON/INI/INF/UDRV/PE/SYS/DLL adapters, CLI, examples and report contract | PR review, full repository suite, Windows and Linux OPL suite, security and architecture gates |
| Weeks 1–2 | v1.1 PE semantics | Import/export normalization, delay-load imports, forwarded exports, resource and relocation directories, DLL dependency graph | Malformed PE corpus, fuzz/property tests, deterministic dependency graph, no binary loading |
| Weeks 3–4 | v1.2 driver semantics | Full INF model/install/service sections, catalog linkage, target OS/architecture decoration, SYS-to-INF-to-UDRV provenance graph | Golden INF/UDRV fixtures, path/hash/architecture provenance, unknowns remain explicit |
| Week 5 | v1.3 configuration contracts | JSON/INI schema declarations; add TOML and XML adapters after format-specific parser review; offline exported registry snapshot inspection; typed diffs and migration plans | Schema conformance and migration preview tests; no writes to live Windows configuration |
| Weeks 6–7 | v1.4 OPL modules | Versioned source-only modules, imports confined to workspace, standard namespaces for PE, driver and config evidence | Deterministic resolution, cycle/depth limits, capability audit; no native or host-code modules |
| Weeks 8–9 | v1.5 developer tooling | Canonical formatter, source maps, machine-readable diagnostics, completion metadata and language-server protocol | Parse/format idempotence, editor protocol tests and stable diagnostics |
| Weeks 10–12 | v2.0 native backend | Rust/Pytyliki implementation of the frozen IR and adapters, cross-platform binary readers and CLI integration | Differential conformance suite against v1 semantics, performance and safety gates |

### Release dependencies

- v1.1 depends on the current v1 typed evidence model and the independent PE parser.
- v1.2 depends on v1.1 PE identity/import evidence and does not duplicate INF/UDRV parsing.
- v1.3 can proceed in parallel with v1.2 once the generic config adapter contract is stable.
- v1.4 must wait for stable diagnostics, module identity and IR compatibility rules.
- v1.5 depends on a formatter-stable grammar and source-span model.
- v2.0 starts only after the IR and artifact evidence schemas stop changing during the preceding conformance window.

### Supported configuration formats

- **v1.0:** JSON and INI, typed scalar reads, duplicate-key rejection for JSON, interpolation disabled for INI.
- **v1.3:** TOML and XML as read-only structured sources; exported .reg text as an offline registry snapshot format. YAML is considered only with an explicitly safe parser and a dependency review.
- **Not a configuration writer:** edits and migrations remain typed, reviewable plans in OPL reports. Applying changes to the live operating system is outside OPL and OPlague's safety contract.

## Explicitly excluded

- Driver/DLL installation, loading, execution, hot-patching or runtime injection.
- Registry, firmware, service or live device mutation.
- Unrestricted filesystem, shell, network or host-library access.
- Automatic malware verdicts or driver compatibility certification.

## Release policy

Each language revision increments the grammar/IR compatibility version when semantics change. Artifact adapters and report schemas are independently versioned. A backend cannot claim conformance until it passes the same parser, type, execution, safety and deterministic-output suite.


## Parallel application-language track

OPL Internet Fullstack v2 is a separate application profile and does not change the inspection guarantees above. Its current executable preview and feature maturity are tracked in [OPL Internet Fullstack Language v1](OPL_INTERNET_FULLSTACK_LANGUAGE_V1.md) and [the O7–O14 roadmap](OPL_FULLSTACK_ROADMAP.md). Existing OPL v1 inspection source remains supported without migration.
