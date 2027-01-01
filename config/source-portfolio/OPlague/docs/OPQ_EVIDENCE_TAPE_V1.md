# OPQ Evidence Tape v1 — forensic case notation

**Owner:** OPlague  
**Extension:** `.opq`  
**Status:** proposed grammar; OPL v1 remains the implemented `.opl` language. No OPQ parser or runtime is claimed by this document.

## 1. Semantic identity

OPQ describes one bounded inspection case as an ordered, append-only evidence tape. It is not a general dataflow language. Its only meaningful objects are:

- a case envelope with a workspace and resource budget;
- admitted local artifacts;
- immutable facts extracted by allowlisted inspectors;
- explicit correlations between facts;
- questions that evaluate already-collected evidence;
- flags and a sealed report projection.

The source order is the evidence order. An alias refers to a typed evidence object, never to a mutable variable or executable module.

## 2. Example

~~~opq
CASE "network-driver-review" ROOT "./fixtures"
LIMIT FILES 64 TOTAL 536870912 EACH 536870912

ADMIT PE "bin/net.sys" AS $driver
ADMIT INF "packages/net.inf" AS $manifest

EXAMINE $driver USING pe.machine, pe.sections, pe.imports, signature.summary
EXAMINE $manifest USING inf.provider, inf.class, inf.hardware_ids

PAIR $driver WITH $manifest ON hardware_ids
ASK $driver.machine IN ["x86_64", "arm64"] OTHERWISE FLAG "architecture-review"
ASK $driver.signature.state == "valid" OTHERWISE FLAG "signature-review"

ISSUE JSON CASE "network-driver-review"
SEAL
~~~

This is a design fixture. It is not valid OPL v1 input and the current CLI must not dispatch it to the OPL v1 parser.

## 3. Grammar sketch

~~~ebnf
casefile     = case_header, budget, { admission | examination | pairing | question | issue }, "SEAL" ;
case_header  = "CASE", string, "ROOT", string ;
budget       = "LIMIT", "FILES", integer, "TOTAL", integer, "EACH", integer ;
admission    = "ADMIT", artifact_kind, string, "AS", alias ;
examination  = "EXAMINE", alias, "USING", field, { ",", field } ;
pairing      = "PAIR", alias, "WITH", alias, "ON", identifier ;
question     = "ASK", boolean_expression, "OTHERWISE", "FLAG", string ;
issue        = "ISSUE", "JSON", "CASE", string ;
alias        = "$", identifier ;
~~~

The final grammar must specify string escapes, field catalogues, expression precedence, path normalization and exact numeric bounds. No unbounded expression grammar is intended.

## 4. Case semantics

**ADMIT** resolves a relative path inside the declared workspace and materializes one supported artifact under the case budget. **EXAMINE** invokes only a named static inspector. **PAIR** computes an exact relation over allowlisted identifiers; it does not declare full hardware compatibility. **ASK** evaluates only after all referenced evidence exists. A false or unknown result appends a flag; it does not overwrite the evidence. **ISSUE** selects a report projection, and **SEAL** closes the case tape.

Evidence entries are immutable and retain source path relative to the workspace, content digest, inspector identity/version, parser warnings and resource-limit outcomes. Unknown evidence remains unknown with a reason. The language has no source-level way to fabricate a missing field.

## 5. Type and effect rules

- Artifact aliases are typed by their declared kind: PE, INF, UDRV, ZIP or CONFIG.
- Field selectors are statically checked against the artifact-kind field catalogue.
- Comparisons require compatible scalar types; arrays support exact membership and overlap only where explicitly defined.
- A comparison involving unavailable evidence evaluates to Unknown, not false and not a guessed default.
- Every operation is read-only. The effect set is exactly `workspace_read`, `static_inspect`, `local_report`.
- Paths cannot escape the workspace. Symlinks, special files, absolute paths and traversal are rejected.
- The source, file count, file bytes, aggregate bytes and parser work are bounded.
- No package payload or inspected DLL is executed or loaded.

## 6. Why OPQ is not PFL, YNI or VAS

OPQ is an evidence chronology over hostile local artifacts. PFL is a typed numeric dependency graph over caller-supplied measurement snapshots. YNI is a repository relationship graph. VAS is an ordered DSP plan over an audio buffer. Their input models, effect sets and failure meanings are intentionally incompatible.

## 7. Implementation gate

OPL v1 and the existing inspection adapters remain authoritative. Before OPQ can be called implemented, add a separate parser/IR, typed inspector binding, workspace sandbox tests, resource-exhaustion tests, Unknown propagation tests and positive/negative case fixtures. Do not silently reinterpret `.opl` source as OPQ.
