# PFL Surface Notation v1 — measurement graph source proposal

**Owner:** Pytyliki  
**Extension:** `.pfl`  
**Semantic core:** existing native C11 PFL dependency graph  
**Status:** proposed textual frontend only. The PFL graph library exists; a source lexer/parser and `.pfl` compiler are not implemented.

## 1. Language identity

PFL source describes a finite measurement graph. A source file is not a sequence of commands. It declares where observations came from, how derived values depend on them, which dimensional bounds apply and what evidence is sealed into one generation.

The host supplies a validated snapshot. PFL does not poll sensors, launch benchmarks, choose CPU affinity or access devices. This keeps measurement acquisition separate from graph evaluation.

## 2. Example

~~~pfl
PFL "cpu-envelope" FROM SNAPSHOT "host-run-001"

OBSERVE host.cpu.logical_cores AS logical : count
OBSERVE host.cpu.physical_cores AS physical : count
OBSERVE host.memory.total_bytes AS ram : byte

DERIVE lanes_per_core := logical / physical : ratio
BOUND lanes_per_core BETWEEN 1 AND 8
CHECK logical >= physical

SEAL "cpu-envelope" VALUES logical, physical, ram, lanes_per_core
~~~

The host-run identifier resolves to an already materialized, validated trace record. It is never a request to collect a fresh measurement.

## 3. Grammar sketch

~~~ebnf
document   = header, { observation | derivation | bound | check }, seal ;
header     = "PFL", string, "FROM", "SNAPSHOT", string ;
observation= "OBSERVE", metric_path, "AS", identifier, ":", unit ;
derivation = "DERIVE", identifier, ":=", expression, ":", unit ;
bound      = "BOUND", identifier, "BETWEEN", number, "AND", number ;
check      = "CHECK", boolean_expression ;
seal       = "SEAL", string, "VALUES", identifier, { ",", identifier } ;
~~~

The executable grammar must define the metric catalogue, unit vocabulary, numeric literal forms, operator precedence, escaping and source spans. Arbitrary names are not sensor capabilities.

## 4. Measurement semantics

- Each OBSERVE node binds one value from the named snapshot and carries its metric identity, unit, source digest, time window, sample count, uncertainty and quality.
- DERIVE creates a pure node whose dependencies must already exist. The graph is acyclic; source order is a stable topological construction order.
- Addition and subtraction require identical units. Division of equal units produces a dimensionless ratio. All other dimensional combinations must be justified by the PFL unit algebra or rejected.
- BOUND is an inclusive numeric range check. CHECK must resolve to boolean.
- SEAL publishes one complete graph generation. If any required node fails, the generation is not partially published.
- Missing, stale, invalid or uncertain measurements retain explicit quality/status metadata. No implicit zero or default may replace them.
- Every derived value retains its dependency path and source provenance.

## 5. Type and effect boundary

The source profile has only measured values, constants, derived scalar values and booleans. It has no mutable variables, functions, loops, recursion, imports, asynchronous tasks, callbacks or host commands. Expressions are pure and bounded.

The allowed host effect is limited to reading the caller-supplied snapshot. Evaluation itself is deterministic and allocation policy remains owned by the existing caller-provided PFL graph buffers. A source file cannot grant permission to touch hardware.

## 6. Distinctiveness rules

PFL is a measurement dependency graph, not an inspection case tape, database query language, audio score or operating-system boot manifest. It does not use SQL records, evidence-admission commands or musical bar notation. The central semantic question is: *which observed measurements support this derived value in this exact generation?*

## 7. Implementation gate

Keep the existing C11 PFL API authoritative. A future frontend must lower to the existing PFL node contract rather than create a second evaluator. Tests must cover cycles, bad units, missing snapshots, uncertainty propagation, invalid bounds, source order, graph capacity and atomic generation publication.
