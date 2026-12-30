# Kaskad — MATLAB-Like Computing Environment and First-Release Target

## Product objective

Kaskad is to evolve from a mathematical research corpus into a practical, reproducible numerical computing environment in the same broad application category as MATLAB. This is an application goal, not a claim of feature parity or a change to the mathematical truth-status policy.

## First-release user journey

1. Install and launch the Kaskad desktop environment.
2. Create a computational project and open an interactive workspace.
3. Enter and evaluate supported expressions or scripts.
4. Work with vectors, matrices, numeric types and documented numerical routines.
5. Visualize data, inspect results and save a reproducible project/report.
6. Link computational output to source inputs, algorithm versions and evidence boundaries.

## Delivery scope

- Desktop application shell with editor/console, project browser, result inspector and plotting surface.
- A stable, tested numerical API for vectors/matrices, linear algebra and core scientific operations; bounds, precision and unsupported algorithms documented.
- Script/interactive execution tied to a defined runtime. Reaper owns new canonical language semantics; Pytyliki supplies native measurement/verification infrastructure. Existing legacy runtime migration must be completed only with tested semantic parity.
- Data import/export, reproducible project metadata, package/library discovery and computational logs.
- Cross-platform build/package matrix, numerical reference tests, error/edge-case tests and clean install/launch smoke tests.

## Scientific integrity

Numerical tests and plots are computational evidence, not mathematical proofs. Kaskad must preserve assumptions, units, precision, algorithm provenance, and distinguish verified theorem, numerical experiment and conjecture.

## Release gate

A first release must support a complete documented desktop workflow on each claimed OS, pass reference numerical tests and round-trip project/data checks, and identify its supported API/runtime slice honestly.

## Definition of first release

A user can install Kaskad, create a project, run documented numerical work, visualize and export results, and reproduce the computation from recorded inputs.