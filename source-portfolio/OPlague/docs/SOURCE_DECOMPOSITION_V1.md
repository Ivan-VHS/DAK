# OPlague source decomposition v1

**Status:** the Rust diagnostics ABI crate is split into explicit wire-contract and native-adapter modules; the Python workbench remains unchanged.  
**Scope:** read-only Windows device/driver inspection, evidence reporting, versioned Pytyliki ABI and compatibility tooling.

## 1. Rust ABI crate

The `oplague-pytyliki-diagnostics-abi` crate now has three responsibility modules:

| Module | Responsibility |
|---|---|
| `src/diagnostics.rs` | stable status constants, `DiagnosticV1` wire type, layout and field-offset assertions, bounded message decoding |
| `src/distance.rs` | ABI-version checks, native function declarations, safe slice validation and distance wrapper |
| `src/iron_syntax.rs` | read-only Iron Syntax AST metadata/provenance validation |

The crate root publicly re-exports `diagnostics::*` and `distance::*`; existing root-level Rust API paths remain available. The `build.rs` contract remains explicit: `PYTYLIKI_LIB_DIR` selects the trusted native library directory. No runtime library discovery or implicit search path is added.

## 2. Python workbench modules

The existing `oplague/` package already separates impact profiles, local-first storage, plugin inspection and in-memory evidence transactions. Those files remain compatibility/workbench implementation sources. The package must continue to be read-only with respect to inspected drivers, firmware and host devices. Do not turn report transactions into device or filesystem writers.

The next migration should split ownership by domain contract and replace each legacy module only when an equivalent Reaper/Pytyliki implementation preserves output schema, deterministic ordering, limits, error behavior and provenance.

## 3. Dependency direction

- Wire types and ABI constants are the lowest-level contract.
- The distance wrapper depends on those wire types and the explicit native ABI.
- Iron Syntax metadata validation is independent of FFI calls and never executes source.
- Inventory/inspection adapters produce evidence records; reports consume those records.
- No package payload is extracted, executed, installed or loaded by this decomposition.

## 4. Verification gates

Run Rust formatting and crate tests with the configured Pytyliki library, verify C/Rust layout and field offsets, test malformed diagnostic lengths and UTF-8, test unsupported ABI versions, and run OPlague's read-only inspection/report tests. Preserve all ABI values, message capacities, exported names and ownership rules.

**This increment is a Rust source refactor with root API re-exports. It does not certify driver compatibility, enable device mutation or complete migration of the Python workbench.**
