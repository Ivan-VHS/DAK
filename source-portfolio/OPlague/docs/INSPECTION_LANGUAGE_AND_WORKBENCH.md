# OPlague Inspection Language and Workbench Architecture

**Status:** proposed target architecture; not implemented by this document.  
**Design revision:** 0.1.0 · 2026-12-02  
**Scope:** declarative authoring, validation, execution and inspection of local driver-evidence workflows.  
**Existing authority:** `docs/ARCHITECTURE.md`, `docs/UDRV_FORMAT_V1.md`, `docs/DRIVER_TARGET_ARCHITECTURE.md`, the current inspection modules and their tests.

## 1. Product identity and hard boundary

OPlague should gain a small, domain-specific language for expressing **what evidence to inspect and how to report it**. It must not become a language for programming, installing, loading, repairing or modifying drivers.

The language is provisionally named **OPlague Inspection Plans (OPQ)**. The proposed source extension is `.opq`. This name and extension are design identifiers, not existing supported formats. The existing `.udrv` extension remains a package/container format and must never be reused for executable plans.

The language exists to make an inspection reproducible, reviewable and explainable:

`local input → typed inspection plan → bounded evidence operations → provenance-preserving result → report`

The following are non-negotiable invariants:

- Device inventory is read-only. Live Plug-and-Play capture is Windows-only and must be represented as an explicit read capability.
- Package content is untrusted. UDRV/INF/ZIP processing remains bounded and metadata-oriented.
- OPQ never extracts, loads or executes package payloads as part of inspection. A separate user-selected runner may execute eligible user-mode code after review when that runner is implemented and qualified; driver, installer, firmware and device operations remain outside that path.
- No registry, service, firmware, device-state or driver-store mutation is expressible.
- No network access is implicit. Offline local analysis is the default.
- A hardware-ID match creates a candidate, not a compatibility or safety verdict.
- SHA-256 establishes byte identity, not publisher authenticity.
- Missing, unsupported or ambiguous evidence remains `Unknown<T>`; the evaluator must not guess.
- A report preserves input fingerprints, operation versions, evidence origins, limits, unknowns and stable diagnostic codes.

OPQ is therefore a constrained inspection language, not a general-purpose language and not a driver package format.

## 2. Language surface

### 2.1. Proposed source form

The following is an illustrative OPQ v0.1 plan. It is **not executable in the current repository**; it defines the intended authoring contract.

```text
plan "candidate-driver-review" {
    input package = package("./candidate.udrv")
    input inventory = snapshot("./device-inventory.json")

    inspect package
        |> validate udrv.v1
        |> verify payload.sha256
        |> classify architecture against inventory.host
        |> match hardware_ids against inventory.devices

    report {
        format = json
        include = [
            package_identity,
            verified_files,
            architecture_evidence,
            candidate_matches,
            unknowns,
            provenance,
            diagnostics
        ]
        require_manual_review = true
    }
}
```

The surface is intentionally declarative. A plan names inputs, composes a finite set of approved inspection operations and declares a report shape. It cannot define arbitrary executable functions, invoke shell commands, load plugins from a package or generate new capabilities.

### 2.2. Initial grammar boundary

The first version should support only:

- one named plan;
- explicit local package and snapshot inputs;
- a fixed inspection pipeline;
- a bounded set of typed operations;
- a structured report declaration;
- comments and source locations.

A compact grammar sketch:

```ebnf
plan          = "plan", string, "{", input+, inspect, report, "}" ;
input         = "input", identifier, "=", source, ";" ;
source        = "package", "(", string, ")"
              | "snapshot", "(", string, ")" ;
inspect       = "inspect", identifier, { "|>", operation } ;
operation     = "validate", "udrv.v1"
              | "verify", "payload.sha256"
              | "classify", "architecture", "against", expression
              | "match", "hardware_ids", "against", expression ;
report        = "report", "{", report_field+, "}" ;
report_field  = "format", "=", ("json" | "text"), ";"
              | "include", "=", list, ";"
              | "require_manual_review", "=", boolean, ";" ;
```

This grammar is an initial contract, not a claim that a parser already exists. New operations require a typed semantic definition, an explicit safety review, conformance vectors and resource bounds before entering the language.

### 2.3. Semantic types

The frontend must not represent all results as unstructured dictionaries. Its typed core should distinguish at least:

| Type | Meaning |
|---|---|
| `PackageSource` | A selected local directory or ZIP container |
| `UdrvManifestV1` | A manifest that passed the v1 structural contract |
| `PayloadEntry` | A declared payload path, size and digest |
| `HashEvidence` | A computed digest and byte-count comparison |
| `DeviceSnapshot` | A versioned, immutable inventory snapshot |
| `HardwareId` | A normalized device identifier |
| `ArchitectureEvidence` | Explicit, non-match or unknown target evidence |
| `CandidateMatch` | An exact-ID candidate relation; never a certification |
| `Unknown<T>` | A deliberately unresolved or unsupported value |
| `InspectionReport` | A deterministic evidence result with provenance |

A conversion from `Unknown<T>` to a known value must require new evidence. No default architecture, inferred signature trust or compatibility verdict may be synthesized from missing data.

## 3. Frontend, IR and execution model

The implementation should be divided into explicit stages:

1. **Lexer:** UTF-8 input, stable token kinds, exact byte/character spans and bounded token sizes.
2. **Parser:** source-preserving syntax tree with recovery at plan and pipeline boundaries.
3. **Resolver:** resolves input names and the finite operation catalogue; rejects unknown names.
4. **Type checker:** verifies input/output types, field existence, operation order and report compatibility.
5. **Effect checker:** rejects capabilities not declared by the selected execution profile.
6. **Plan compiler:** emits canonical, versioned OPIR; it does not execute input files.
7. **Bounded executor:** dispatches approved operations to the existing inspectors and adapters.
8. **Evidence assembler:** creates a stable provenance graph and report envelope.

The intended intermediate representation is called **OPIR**. Its v1 contract should be a versioned JSON data format with a JSON Schema, canonical key and collection ordering, explicit operation identifiers, declared inputs, resource limits and an effect manifest. OPIR is data, not executable bytecode. It must not contain arbitrary Python, shell, native code or payload-derived instructions.

Every IR operation must carry:
- a stable operation ID and version;
- source span and originating plan ID;
- typed input and output references;
- declared read capabilities;
- configured resource limits;
- stable failure and unknown reason codes.

The OPIR verifier rejects unknown major versions, undeclared operations, missing fields, invalid references, cycles in a linear pipeline and any capability outside the allowed profile.

## 4. Effects and determinism

The language separates pure analysis from access to the outside world.

| Capability | Initial policy |
|---|---|
| Read selected package bytes | Allowed, bounded, local only |
| Read supplied inventory snapshot | Allowed, local only |
| Capture Windows PnP inventory | Explicit optional read capability; Windows only |
| Write inspection report | Explicit destination and user confirmation |
| Network access | Not available in OPQ v0.1 |
| Run a separately selected user-mode executable or test target | Outside the OPQ DSL; only through a separate, explicitly requested and qualified supervised runner when available |
| Execute driver, installer or firmware payload; load a kernel driver | Forbidden |
| Execute shell commands from an OPQ plan | Forbidden; OPQ remains a declarative inspection language, not a general command runner |
| Install, load, unload or remove driver | Forbidden |
| Modify registry, services, firmware or device state | Forbidden |

After inputs have been materialized as immutable package/snapshot values, evaluation must be deterministic. The same bytes, plan version and operation versions produce the same semantic report payload. Environment capture time and host metadata belong in a separate provenance envelope; they must not silently alter the pure inspection result.

Output ordering, diagnostic identifiers, normalization rules and JSON serialization must be stable. Localized UI text may vary by locale; machine-readable diagnostic codes and semantic results may not.

Resource limits are part of the type/effect contract, not optional UI preferences. UDRV v1 must retain the current limits: 4 MiB manifest, 10,000 archive entries, 512 MiB per payload file, 2 GiB aggregate payload and 1 MiB hash read buffer. A plan cannot raise a limit above the inspector's compiled maximum.

## 5. Reuse of the existing system

OPQ must orchestrate—not duplicate—the existing evidence capabilities:

- UDRV v1 validation remains governed by `docs/UDRV_FORMAT_V1.md` and the current bounded inspector.
- Architecture classification retains the three outcomes `explicit_match`, `explicit_nonmatch` and `unknown`.
- Hardware-ID comparison retains exact normalized candidate semantics.
- Existing inventory, INF/ZIP, Authenticode, report, snapshot and metric modules remain the owners of their respective evidence.
- The current JSON report fields and report-envelope contracts remain stable unless a separately versioned migration is approved.

The current `tools/udrv_inspector.py` is a bounded command-line inspector. OPQ is a proposed authoring and composition layer above such capabilities; it must not silently replace or weaken their checks. Each integration is accepted only after differential tests show parity with the existing module for valid, invalid, boundary and adversarial fixtures.

## 6. Workbench / IDE

The first IDE should extend the existing OPlague desktop workbench. The current application uses Tkinter/ttk and already has device, package, metrics and compatibility views. The design does not introduce Electron, WebView2 or a second browser runtime.

The planned **Inspection Plans** workspace contains:

- a source editor with OPQ syntax colouring, bracket matching and source-aware diagnostics;
- a plan outline showing inputs and pipeline stages;
- context-aware completion from the finite operation/type catalogue;
- an IR view showing resolved operation order, types, effects and resource budgets;
- a dry-run panel that explains what will be read and what will not be touched;
- a fixture selector for package and inventory test data;
- an evidence graph with links from report fields to source inputs and operations;
- a report preview with unknowns and manual-review requirements visible;
- a run history keyed by plan fingerprint and input fingerprints.

The editor, CLI and CI must use the same lexer, parser, type checker and diagnostic catalogue. No UI-only interpretation of the language is allowed. Editing a plan must never launch an inspection until the user explicitly runs it; report writing requires a separate confirmed destination.

## 7. Diagnostics and failure recovery

Diagnostics are structured values, not formatted strings. Each diagnostic contains a stable code, severity, source span, operation ID where applicable, short message, explanation, evidence context and a safe correction hint.

The parser should recover after a malformed input declaration or pipeline stage so the editor can display later diagnostics. Recovery is for authoring only: any plan with syntax or type errors is non-executable.

The compiler must distinguish:
- syntax errors;
- unknown identifiers and operations;
- type mismatches;
- invalid operation order;
- forbidden effects;
- unsupported format versions;
- resource-budget violations;
- inspection failures;
- absent evidence and genuinely unknown results.

A missing signature record must not become an invalid signature. An unknown architecture must not become an architecture mismatch. A candidate edge must not become a compatibility verdict.

## 8. Mapping the twenty language principles to OPlague

| Principle | OPlague-specific realization |
|---|---|
| Ontology | Explicit evidence types, unknown values and provenance; no generic “driver status” scalar |
| Semantic density | A small pipeline grammar whose operations correspond to bounded evidence transformations |
| Tool autonomy | One shared compiler/checker/executor contract for CLI, desktop and CI |
| Mathematical formalization | Exact limits, normalization, hash and matching contracts; no unjustified compatibility theorem |
| Abstraction economy | A small fixed operation catalogue; no arbitrary macros or plugin execution in v0.1 |
| Determinism | Immutable inputs, stable ordering, fingerprints and versioned operations |
| Explicitness | All sources, reads, report writes and manual confirmations are visible |
| Error ergonomics | Stable diagnostics with spans, explanations and safe correction hints |
| Ecosystem integrity | OPIR schema, fixtures, docs, CLI and desktop editor share one contract |
| Aesthetic clarity | A short declarative pipeline and readable report structure |
| Modularity | Separate frontend, resolver, type/effect checker, adapters and evidence assembler |
| Future readiness | Versioned IR and operation capabilities; new platforms add explicit adapters |
| Community | Publish grammar, limits, examples, conformance corpus and security model |
| Continuous verification | Golden plans, negative fixtures, resource-limit tests and deterministic snapshots |
| Distinct identity | An evidence-inspection language, not a driver updater or generic scripting clone |
| Transparent implementation | Inspectable transformation from source to OPIR to report |
| International thought | Localized diagnostics and UI over stable language tokens and machine codes |
| Entropy resistance | Formatter, linter, dependency view and safe rename/refactor support |
| Human focus | Dry-run, explainable evidence, recoverable editing and visible unknowns |
| Completeness | A deliberately small v0.1 with exact boundaries rather than a large, unsafe language |

## 9. One-cycle build and verification contract

A release-grade OPQ toolchain must execute one sequential, reproducible cycle:

`clean checkout → toolchain check → frontend build → grammar/type/effect tests → OPIR validation → inspector parity → security/resource tests → desktop integration tests → package`

The cycle records the commit, toolchain versions, grammar/IR versions, test set, results and artifact hashes. CI success proves only the checks that actually ran on that commit. It does not certify drivers or establish compatibility.

Required conformance groups:

1. canonical valid plans and stable round trips;
2. malformed syntax with recovery and non-executable status;
3. unknown operations, missing fields and type mismatches;
4. forbidden effect attempts;
5. invalid UDRV manifests, duplicate JSON keys and path traversal;
6. ZIP duplicates, symlinks, special files and encrypted entries;
7. missing/undeclared payload files, size boundaries and hash mismatches;
8. unknown architecture and absent inventory evidence;
9. stable reports across repeated runs on identical frozen inputs;
10. cancellation, resource exhaustion and interrupted report writing.

## 10. Delivery sequence and truthfulness of status

| Stage | Deliverable | Acceptance condition |
|---|---|---|
| 0 — language contract | Grammar, type catalogue, effect table and security invariants | Reviewed, versioned design |
| 1 — frontend | Lexer, parser, AST, source spans and diagnostics | Golden parser corpus and recovery tests |
| 2 — static semantics | Resolver, type checker and effect checker | Invalid plans cannot reach execution |
| 3 — OPIR | Canonical IR, schema and verifier | Version, reference and capability checks pass |
| 4 — execution | Adapters over existing inspectors | Differential parity and bounded-resource tests |
| 5 — IDE | Tkinter/ttk Inspection Plans workspace | Editor and CLI share frontend; no implicit runs |
| 6 — release | Documentation, examples, conformance suite and reproducible packaging | Clean one-cycle verification |

**Current status:** OPQ, its parser, OPIR and IDE workspace are proposed here; they are not present as implemented features in the inspected baseline. Existing OPlague inspection capabilities remain authoritative until an integration passes its tests. No feature claim or README capability matrix should be updated to `DONE` solely because this architecture document exists.
