# Kaskad Scientific Studio — product and systems architecture v1

**Status:** target architecture with a small Reaper starter module added separately.  
**Product:** Kaskad Studio.  
**Contract:** kaskad.scientific-studio/v1.  
**Purpose:** evolve Kaskad from a mathematical research repository and read-only workbench into an integrated scientific-computing environment.

## 1. Product boundary

Kaskad Studio is not a GUI wrapper around the existing K3 package. It is a workspace for scientific and engineering work from raw data to reproducible result:

~~~text
project
  -> data and assumptions
  -> Reaper source / visual workflow
  -> numerical or symbolic execution
  -> diagnostics and visualization
  -> experiment comparison
  -> evidence bundle / report / export
~~~

K3 remains a distinctive, rigorously documented mathematical subsystem. General numerical computing, data analysis, visualization, simulation, engineering toolboxes and research operations become first-class platform domains.

The aspiration is to compete with MATLAB as an integrated engineering environment and to exceed established tools in selected end-to-end workflows. "Superior" is a benchmark outcome, not a repository slogan; no speed or feature-parity claim is made by this architecture.

## 2. User-facing workspace

The main window should be a persistent, dockable workspace with the following zones.

| Zone | Main views | Required interactions |
|---|---|---|
| Navigation | Project, files, datasets, models, packages | Search, filters, version/status, open/reveal |
| Authoring | Reaper editor, notebook cells, workflow canvas | Completion, diagnostics, run selection, source map |
| Execution | Command workspace, run queue, console | Interrupt, cancel, rerun, inspect, copy/export |
| Data | Variable inspector, data explorer, schema panel | Sort, filter, slice, units, nulls, memory |
| Visualization | Plot Studio, 3D scene, dashboards | Zoom, pan, probe, link selections, export |
| Model | Solver, optimizer, simulation and model inspectors | Parameters, constraints, tolerances, residuals |
| Evidence | Run provenance, claim links, assumptions, comparison | Diff runs, inspect source hashes, export evidence |
| Extensions | Toolbox browser, package and provider registry | Resolve versions, inspect permissions, enable/disable |

### Interaction rules

- A selection in one view should be linkable to matching data in other views without losing the current experiment context.
- Every running task exposes its state, cancellation path and resource consumption.
- Errors point to actionable source spans or data locations; no hidden silent coercion.
- Panels can be rearranged and restored from named workspace layouts.
- Keyboard navigation, screen-reader labels, high-DPI rendering, reduced motion and high-contrast modes are product requirements.
- Dark/light themes use IVHS semantic tokens. Data series retain their scientific meaning and are not recolored to satisfy brand quotas.

## 3. Platform layers

### 3.1 Project and asset layer

A project is a versioned, portable directory with a small manifest and explicit artifact references. The target layout is:

~~~text
<project>/
  kaskad.project.json
  source/
    *.rpr
  data/
    raw/
    derived/
  notebooks/
  workflows/
  models/
  figures/
  reports/
  experiments/
  packages.lock.json
~~~

The manifest records project identity, schema version, default units, entry points, dependencies and relative asset references. Data files remain independently inspectable. Derived data records its input hashes and transformation identity.

### 3.2 Language and execution layer

Reaper is the canonical source language for mathematical and domain logic. The execution contract must identify:

- source identity and version;
- typed input and output shape;
- numerical domain and precision;
- preconditions, postconditions and failure behavior;
- permitted effects and host capabilities;
- resource budget and cancellation points;
- deterministic settings and random seed;
- backend identity and conformance level.

The present .rpr syntax profile has functions, lists, indexing, loops, conditionals and flow composition. It does not yet provide a complete module system, full static type model, general native runtime, tensor engine or universal package API. New platform features must not be built on reserved-but-unimplemented keywords.

### 3.3 Numerical data plane

The target data plane separates logical value semantics from storage and execution:

| Concept | Contract needed |
|---|---|
| Scalar | integer width/exactness, float precision, complex support, rational/interval values |
| Array | rank, shape, dtype, strides, storage order, ownership and views |
| Matrix/tensor | shape-safe operations, broadcasting rules and dimension diagnostics |
| Units | explicit quantity, dimension, conversion and incompatible-unit failure |
| Missing data | distinct null/NaN/masked semantics and propagation policy |
| Sparse data | canonical index format, duplicate handling and deterministic traversal |
| Lazy data | execution graph, materialization boundary and cache invalidation |
| Device buffer | provider identity, lifetime, transfer semantics and synchronization |

A value must never silently change from exact integer to floating point, lose units or drop missing-value information. A conversion is explicit and recorded.

### 3.4 Algorithm and toolbox layer

The intended toolbox catalogue is split into independently versioned domains:

1. **Core numerics:** arrays, matrix operations, decomposition, sparse algorithms and automatic differentiation.
2. **Numerical analysis:** quadrature, interpolation, differentiation, nonlinear equations, ODE/PDE solvers and numerical error estimation.
3. **Optimization and statistics:** constrained/unconstrained solvers, robust statistics, inference, uncertainty and sensitivity.
4. **Symbolic engine:** expression trees, exact simplification, assumptions, symbolic differentiation/integration and generated code.
5. **Data analysis:** import, schema profiling, joins, grouping, time series and feature workflows.
6. **Visualization:** line/scatter, bars, surfaces, meshes, contours, vector fields, heatmaps, graph plots and animated series.
7. **Signal and image:** spectral analysis, filtering, convolution, transforms, resampling, image geometry and color-space-aware processing.
8. **Systems and control:** transfer/state-space models, stability analysis, state estimation, control design and system identification.
9. **Simulation:** discrete, continuous and stochastic simulations with explicit solver and seed contracts.
10. **ML and AI:** dataset preparation, experiment tracking, model evaluation and provider-gated training/inference.
11. **Research:** notebook, citation, claim registry, proof records and reproducibility exports.

The module manifest is [platform/manifest.v1.json](../platform/manifest.v1.json). It is the status source for this target catalogue.

### 3.5 Visualization and reporting layer

Plotting is a core computation surface, not an afterthought. Each visual is a structured scene tied to source data:

- 2D and 3D coordinate systems with axis/unit metadata;
- surfaces, meshes, contours and heatmaps;
- uncertainty bands, error bars and residual plots;
- vector fields, phase portraits and network graphs;
- linked brushing and selection across charts and tables;
- animation frames tied to simulation time or parameter sweeps;
- SVG/PDF/raster export with accessible descriptions and reproducible settings.

A chart must expose the mapping from data columns to visual channels. Sampling, downsampling and interpolation used only for display must be disclosed and must not mutate the underlying dataset.

### 3.6 Workflow and notebook layer

A workflow is a typed directed graph. Each node declares inputs, outputs, effects and resource requirements. The scheduler validates graph structure before execution and produces an ordered run plan. Cycles are rejected unless a node belongs to a declared iterative solver contract.

A notebook is an ordered set of Reaper-backed cells with explicit dependencies. Execution records the cell source hash, input hashes, environment, output hash and invalidation reason. Cached output is reused only when all declared inputs and the execution contract still match.

### 3.7 Runtime and acceleration layer

The first reliable execution target is deterministic local CPU execution. Acceleration providers are introduced behind the same typed operation contracts:

- scalar/reference execution;
- optimized CPU kernels;
- SIMD;
- parallel CPU;
- GPU/device providers;
- optional remote execution.

Providers must pass the same conformance vectors and numerical tolerance suite. Exact operations cannot be silently redirected to approximate kernels. GPU presence or an API adapter alone does not prove acceleration.

## 4. Interchange and persistence contracts

The initial project format should remain inspectable and versioned:

| Artifact | Target format | Main invariants |
|---|---|---|
| Project metadata | [kaskad.project.json schema](../schemas/kaskad_project_v1.schema.json) | Stable ID, schema version, relative paths |
| Source | .rpr | Canonical Reaper source and source map |
| Workflow | [kflow schema](../schemas/kaskad_workflow_v1.schema.json) | Typed nodes, stable IDs, dependency graph |
| Notebook | [notebook schema](../schemas/kaskad_notebook_v1.schema.json) | Ordered cells, dependency and output references |
| Dataset metadata | [dataset schema](../schemas/kaskad_dataset_v1.schema.json) | Schema, units, null semantics and content hash |
| Experiment | [experiment schema](../schemas/kaskad_experiment_v1.schema.json) | Source/data hashes, parameters, backend and seed |
| Plot scene | [plot schema](../schemas/kaskad_plot_v1.schema.json) | Data bindings, scales, units, visual mapping |
| Report bundle | .kreport directory/archive | Inputs, outputs, figures and provenance |

These are versioned metadata schemas; they do not yet imply a completed project loader, dataset adapter, workflow scheduler, notebook runtime or plot renderer. Data adapters should be selected through an explicit import preview that reports unsupported types and lossy conversions before commit.

## 5. Evidence and trust model

A successful run answers "what did this implementation calculate for these inputs?" It does not by itself answer "is the mathematical statement true?".

Kaskad must keep separate records for:

- definitions and assumptions;
- conjectures and open questions;
- formal proofs and independent reviews;
- finite enumerations and exact reference-vector checks;
- approximate numerical experiments;
- performance measurements;
- imported external data and their provenance.

Every experiment bundle should preserve input hashes, source commit, Reaper version, backend/provider version, parameters, units, precision, tolerances, seed, machine profile, logs and output hashes. Numerical results should include residual/error diagnostics when applicable.

## 6. Performance and superiority gate

Kaskad must not claim a universal performance lead. Build a public benchmark suite with named workload families:

- dense and sparse linear algebra;
- exact integer/rational workloads including K3 operations;
- FFT and signal workloads;
- ODE/PDE and simulation workloads;
- data import/grouping/join workloads;
- optimization and statistical workloads;
- plot rendering and interactive update latency;
- cold-start, warm-start, peak memory and project-open latency.

Compare the same algorithms, input dimensions, precision, numerical tolerances, thread counts and hardware. Separate startup from steady-state time; report medians and dispersion over repeated runs; publish raw measurements and harness versions. Compare the same task against MATLAB, Julia, Python/NumPy and Octave where equivalent semantics exist. A single microbenchmark is not a product-level superiority claim.

## 7. Delivery sequence

### Phase A — foundation

- Adopt Kaskad Studio product identity and module registry.
- Add Reaper numerical primitives that fit the implemented syntax profile.
- Freeze the project, experiment, dataset and workflow envelope schemas.
- Add source-level and numerical conformance tests.
- Define error, cancellation and resource-budget contracts.

### Phase B — usable scientific core

- Typed array/matrix storage and shape-safe operations.
- Command workspace, variable inspector and data explorer.
- Core linear algebra and numerical analysis with reference vectors.
- Reproducible experiment record and run comparison.

### Phase C — visual engineering workspace

- Plot Studio with linked data inspection.
- Reaper editor integration and notebook cells.
- Typed workflow canvas, dependency validation and cancellation.
- Report/export bundles with provenance.

### Phase D — domain toolboxes

- Signal/image processing, statistics, optimization, symbolic mathematics.
- ODE/PDE solvers, control and system identification.
- ML/AI provider interfaces and experiment tracking.

### Phase E — measured acceleration

- CPU/SIMD/parallel kernels and GPU providers.
- Backend conformance, numerical stability and memory ownership gates.
- Published performance comparisons and workload-specific optimization.

## 8. Current implementation statement

On the inspected baseline, Kaskad has an exact finite K3 reference package, a mathematical research corpus, C11 native search/function-access utilities, a static research site and a read-only Win32 research workbench. The existing Kaskad policy explicitly says Reaper should own canonical mathematical logic but also records that legacy Python/JavaScript code and compatibility wiring remain. Reaper itself documents a partial native AOT subset and a compatibility runtime.

This architecture and the starter Reaper source do not convert those planned capabilities into shipped software. The next acceptance milestone is a Kaskad CI job that checks the starter .rpr source against the versioned Reaper conformance profile, followed by independently tested array and matrix contracts.

## 8.1. Implemented foundation increment on the Studio branch

The current implementation branch adds the following source surfaces:

| Surface | Added source | Current qualification |
|---|---|---|
| Typed arrays | platform/reaper/typed_array_engine.rpr | Reaper flat descriptors; rank/shape/dtype validation, flat and multidimensional indexing, update/reshape, rank-one slice, flatten, elementwise operations, sum and dot |
| Dense matrices | platform/reaper/matrix_engine.rpr | Row-major matrix construction/access, row/column extraction, arithmetic, transpose, matrix-vector/matrix multiplication, identity, trace, Frobenius norm, f64 partial-pivot determinant, solve and inverse |
| Numerical runtime | platform/reaper/numerical_runtime.rpr | Derivative/gradient, trapezoid and Simpson quadrature, bisection, Newton and scalar RK4 |
| Plot scenes | platform/reaper/plot_engine.rpr | Validated 2D line scene and bounds |
| Plot geometry | native/studio/src/plot_engine.c | Portable C11 series validation, auto-bounds, viewport transform, hit testing and nice ticks |
| Desktop host | native/studio/src/studio_main.c | Win32 project/source surface, open/save, Reaper CLI worker, numeric CSV preview, 2D GDI plot and console |

This is an initial vertical slice, not a complete MATLAB replacement. Reaper arrays are currently represented by bounded runtime lists; there are no native zero-copy numeric buffers, stride views, SIMD kernels or sparse matrices. Determinant and solve use f64 partial pivoting and are approximate. The desktop imports only two numeric CSV columns and currently renders 2D line plots. There is no 3D scene renderer, notebook runtime, full workflow canvas or GPU provider in this increment.

The native Plot Engine has portable unit tests. The Reaper source is checked by the new pinned-runtime workflow and the Win32 desktop is compiled by the Windows CI matrix. Until those jobs pass on this branch, these new source features retain the manifest state added_unverified.

## 9. Acceptance checklist

- [ ] Project, experiment, dataset, workflow and plot formats have versioned schemas.
- [ ] Reaper source has parser/runtime/native support status per feature.
- [ ] Array semantics cover rank, shape, dtype, order, views and missing values.
- [ ] Numerical algorithms have independent reference vectors and failure cases.
- [ ] Plot scenes preserve data-to-visual provenance and disclose display transforms.
- [ ] Execution can be cancelled and reports bounded resource use.
- [ ] Experiment exports are reproducible on a clean checkout.
- [ ] All backend providers pass the same applicable conformance suite.
- [ ] Published performance claims link to raw benchmark artifacts.


## 10. Engine increment v2 — implementation boundary

The Reaper source now also contains a canonical sparse CSR reference module and a descriptive-statistics module. CSR v1 validates sorted, unique, zero-free row storage and supports dense conversion, element lookup, density, sparse addition, scalar scaling and matrix-vector products. Statistics v1 implements Welford-style moments, sample/population variance, paired covariance and simple ordinary least-squares regression with residual diagnostics. Their committed smoke vectors run through the pinned Reaper compatibility workflow. These modules remain list-backed reference implementations; they do not imply native sparse kernels, optimized large-array storage, MATLAB parity or inference/optimization coverage. See [Engine Increment v2](KASKAD_SCIENTIFIC_STUDIO_ENGINE_INCREMENT_V2.md).


## 11. Adaptive integration and bounded optimization increment

The Reaper layer additionally defines scalar adaptive Dormand-Prince 5(4) integration with embedded error estimation, absolute/relative tolerances, bounded step adjustment, attempt limits and explicit accepted/rejected/converged diagnostics. It also defines golden-section minimization for a caller-supplied unimodal scalar objective on a finite interval. These first reference implementations are covered by the Scientific Studio smoke source. Vector-state and stiff ODE solvers, event detection, multidimensional and constrained optimization, and optimized native kernels remain outside the current implementation boundary.
