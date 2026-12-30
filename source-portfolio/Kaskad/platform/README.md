# Kaskad Scientific Studio

Kaskad is evolving from a mathematical research corpus into an integrated scientific-computing environment. The product direction is Kaskad Studio: one local-first workspace for data, Reaper scripts, numerical experiments, models, visualizations, reproducible workflows and research evidence.

This directory is the product/platform layer. Canonical mathematical research remains under docs/ and is not replaced by application-generated summaries.

## Product contract

The user workflow is continuous: create a project; import and inspect data; explore values and write Reaper scripts; compose calculations and simulations; execute experiments with explicit precision and resource settings; inspect tables, plots and diagnostics; compare runs; export a reproducible report or artifact.

K3 remains a first-class mathematical subsystem inside the environment. It is no longer the definition of the entire product.

## Workspace surfaces

| Surface | Responsibility |
|---|---|
| Project Navigator | Files, datasets, scripts, experiments, models and outputs |
| Reaper Editor | Source editing, diagnostics, refactoring and execution |
| Command Workspace | Interactive calculations, history and structured output |
| Variable Inspector | Values, dimensions, types, units, memory and provenance |
| Data Explorer | Preview, schema, missing values, filters and transformations |
| Plot Studio | Linked 2D/3D plots, heatmaps, contours, vector fields and animation |
| Model & Simulation Lab | Parameters, initial conditions, solver settings and result comparison |
| Workflow Canvas | Typed nodes, dependencies, execution order and reusable pipelines |
| Evidence Inspector | Assumptions, input snapshots, run logs, tolerances and claim links |
| Report Builder | Reproducible reports, notebooks, figures and export bundles |

The target shell is dockable, keyboard-first, high-DPI and accessible. It supports light and dark modes using IVHS Triad 22 semantic tokens. Scientific plots preserve data meaning and are not blindly recolored to match the brand.

## Product modules

The canonical capability inventory is [manifest.v1.json](manifest.v1.json). The intended toolbox covers:

- Core computing: typed scalars, arrays, matrices, tensors, exact and rational values, complex values, units and missing-data semantics.
- Numerical mathematics: linear algebra, interpolation, integration, differentiation, root finding, optimization, statistics and diagnostics.
- Symbolic mathematics: expression trees, assumptions, exact transformations and proof-aware derivations.
- Data science: import, cleaning, joins, grouping, feature preparation and reproducible datasets.
- Visualization: scientific 2D/3D graphics, surfaces, contours, heatmaps, vector fields, networks, dashboards and animation.
- Engineering: signal and image processing, control systems, ODE/PDE solvers, parameter estimation and system identification.
- Simulation: deterministic and stochastic runs, sensitivity analysis and parameter sweeps.
- AI/ML: experiment tracking, model evaluation and provider-gated training/inference.
- Research operations: notebooks, experiment histories, provenance, citations, evidence classification and reproducible reporting.
- Extensibility: versioned toolbox packages and capability-gated CPU/GPU/remote providers.

A module is not considered shipped merely because it appears in this list. Its state is defined in the manifest and by its acceptance tests.

## Architecture and ownership

The authoritative design is [Kaskad Scientific Studio Architecture v1](../docs/KASKAD_SCIENTIFIC_STUDIO_ARCHITECTURE_V1.md).

- Reaper owns canonical mathematical and domain logic.
- Pytyliki is the intended native verification and bounded tooling layer under the existing Kaskad language policy.
- Native platform adapters expose explicit host capabilities; they do not silently redefine mathematical results.
- K3 research records, proof statuses and claim identities remain canonical in the research corpus.
- Data, execution traces and generated artifacts carry versioned schemas and provenance.
- CPU, SIMD, parallel and GPU execution are providers behind a capability contract. A provider is advertised only after conformance and benchmark evidence exists.

The current Reaper implementation still has a compatibility runtime and a partial native AOT subset. The new Reaper source in platform/reaper/scientific_numerics.rpr uses the implemented grammar profile and is marked added, not yet runtime-verified in Kaskad CI. It is not a claim of full native execution or backend parity.

## Current reality vs target

| Capability | State |
|---|---|
| Exact finite K3 arithmetic | Existing reference implementation and tests; language migration remains incomplete |
| Research documents and claim/evidence records | Existing canonical corpus |
| Native search and function-access utilities | Existing C11 targets |
| Research desktop | Existing read-only Win32 workbench; not yet Kaskad Studio |
| Typed arrays and dense matrices | Reaper v1 source added; runtime smoke pending CI |
| Numerical Runtime | Reaper v1 source added: quadrature, derivative, root finding, gradient and scalar RK4; runtime smoke pending CI |
| Plot geometry | Portable C11 bounds, mapping, hit-testing and ticks; local unit test passed |
| Plot Studio scene | Reaper line-scene descriptor plus native 2D GDI plot; first increment |
| Kaskad Studio Desktop | Native Win32 source added; Windows compile/runtime pending CI |
| Full tensors, sparse matrices and optimized matrix kernels | Specified target; not shipped |
| Interactive 3D plotting, dashboards and animation | Specified target; not shipped |
| Notebook, workflow canvas and data explorer | Specified target; not shipped |
| Optimizers, ODE/PDE solvers, ML and GPU providers | Roadmap; not shipped |

## Versioned workspace contracts

The first portable envelopes now have JSON Schema contracts:

- [Project manifest](../schemas/kaskad_project_v1.schema.json)
- [Dataset manifest](../schemas/kaskad_dataset_v1.schema.json)
- [Workflow graph](../schemas/kaskad_workflow_v1.schema.json)
- [Notebook](../schemas/kaskad_notebook_v1.schema.json)
- [Experiment record](../schemas/kaskad_experiment_v1.schema.json)
- [Plot scene](../schemas/kaskad_plot_v1.schema.json)

These schemas define metadata and interchange boundaries, not a completed runtime, importer, scheduler or renderer. Schema validation and versioned migration fixtures still need to be added to Kaskad CI.

## Engine implementation v1

The Reaper modules are split by responsibility:

- [Typed Array Engine](reaper/typed_array_engine.rpr) — portable flat descriptor with dtype, rank, shape and row-major data; constructors, casts, validation, flat and multidimensional coordinate indexing, reshape, rank-one slicing, flattening and elementwise operations.
- [Matrix Engine](reaper/matrix_engine.rpr) — rank-two construction, row/column access, element access, addition/subtraction, transpose, row/column extraction, matrix-vector and matrix multiplication, identity, trace, Frobenius norm squared, partial-pivot f64 determinant, Gaussian solve and inverse.
- [Numerical Runtime](reaper/numerical_runtime.rpr) — finite-difference derivative/gradient, trapezoid and Simpson quadrature, bisection, Newton and scalar RK4.
- [Plot Engine](reaper/plot_engine.rpr) — validated 2D line scene descriptor and automatic numeric bounds.
- [Studio smoke source](reaper/scientific_studio_smoke.rpr) — array, matrix, quadrature, root and plotting assertions used by CI.

The Array descriptor is list-backed in the current Reaper reference runtime. It is a typed logical representation, not yet a zero-copy native buffer. Matrix solve and determinant convert to f64 and are approximate numerical procedures; they do not preserve exact arithmetic. The array v1 slice is limited to rank 1..8, with slicing only for rank-one arrays. These limitations are deliberate and visible in the module contracts.

The portable native Plot Engine lives in ../native/studio/. It validates finite point series, computes plot bounds, maps data coordinates to a viewport, performs hit tests and generates readable axis ticks. Its C11 unit test is portable to Linux and Windows.

The Windows-only kaskad_studio target is a real Win32 desktop host with source editing, open/save, Reaper CLI execution, bounded CSV preview, a GDI plot surface and a console. It calls the installed Reaper CLI; it does not embed Python or reimplement numerical algorithms in C. See [Native Studio Desktop](../native/studio/README.md).

## Local development

The Reaper starter module is platform/reaper/scientific_numerics.rpr. It uses the implemented Reaper syntax profile: craft, make, vary, change, each, loop while, when, yield, indexing and the :: pipeline operator.

Check it with a compatible Reaper checkout/toolchain:

~~~sh
python -m reaper --check --syntax-only platform/reaper/typed_array_engine.rpr
python -m reaper --check --syntax-only platform/reaper/matrix_engine.rpr
python -m reaper --check --syntax-only platform/reaper/numerical_runtime.rpr
python -m reaper --check --syntax-only platform/reaper/plot_engine.rpr
python -m reaper platform/reaper/scientific_studio_smoke.rpr
~~~

This command exercises the current compatibility frontend/runtime path. It does not establish native AOT support. Kaskad CI still needs a Reaper conformance invocation before this source can be called verified.

## Native desktop build

On Windows with CMake and a C11 compiler:

~~~powershell
cmake -S . -B build/studio -A x64
cmake --build build/studio --config Release --target kaskad_studio
ctest --test-dir build/studio -C Release --output-on-failure
~~~

The project-wide Scientific Studio workflow pins the Reaper toolchain revision, parses the new modules, executes the smoke program and builds/tests the native C11 targets on Linux and Windows.

## Engineering rule

Do not market Kaskad as faster or more capable than MATLAB, Julia, Python/NumPy or other scientific platforms until a reproducible workload suite supports the comparison. The target is to exceed them in an integrated workflow and selected measurable workloads, not to replace evidence with slogans.


## 2026-12 engine increment

The current Reaper reference implementation adds [Sparse CSR Engine v1](reaper/sparse_csr_engine.rpr) and [Statistics Engine v1](reaper/statistics_engine.rpr). See [the increment record](../docs/KASKAD_SCIENTIFIC_STUDIO_ENGINE_INCREMENT_V2.md) for descriptor invariants, supported operations, numerical boundaries and verification status. Both modules are listed as added-unverified until the pinned runtime workflow passes.


## Additional numerical tools

The Reaper reference layer now includes [Adaptive ODE Engine v1](reaper/adaptive_ode_engine.rpr) (scalar Dormand-Prince 5(4), explicit error control and accepted/rejected step accounting) and [Bounded Optimization Engine v1](reaper/optimization_engine.rpr) (golden-section minimization over a supplied unimodal interval). Their runtime smoke cases are part of the pinned Scientific Studio workflow. These are bounded first implementations, not a general-purpose stiff/vector ODE suite or multidimensional optimization toolbox.
