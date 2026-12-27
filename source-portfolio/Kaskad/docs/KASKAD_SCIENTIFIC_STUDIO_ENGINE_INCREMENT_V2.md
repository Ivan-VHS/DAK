# Kaskad Scientific Studio — engine increment v2

**Status:** source added; execution remains gated by the pinned Reaper CI workflow.  
**Canonical language:** Reaper.  
**Scope:** sparse CSR primitives and descriptive statistics / simple linear regression.

## Sparse CSR v1

The module platform/reaper/sparse_csr_engine.rpr defines the descriptor:

    ["kaskad.sparse.csr/v1", rows, columns, row_offsets, column_indices, values, dtype]

The contract requires zero-based row offsets, a first offset of zero, a final offset equal to the stored-value count, monotonic row spans, in-range columns, strictly increasing column indexes per row, matching numeric dtypes, and no explicitly stored zero values. This gives each sparse matrix one canonical row-compressed representation.

Implemented operations:
- construct and validate a CSR descriptor;
- convert a rank-two typed dense array to CSR using an explicit zero tolerance;
- inspect shape, stored element count and density;
- retrieve an element, returning zero for an unstored coordinate;
- sparse matrix-vector multiplication;
- sparse matrix addition using a merge of sorted row indexes;
- scalar scaling with zero elimination;
- convert back to a dense typed array.

The Reaper representation remains list-backed. These routines establish reference semantics and conformance vectors, not a high-performance sparse storage backend. Sparse matrix-matrix multiplication, CSR/CSC/COO interchange, sparse factorizations, iterative solvers, preconditioners, parallel kernels and GPU execution are not included.

## Statistics v1

The module platform/reaper/statistics_engine.rpr accepts finite numeric rank-one typed arrays and implements:
- online mean and second central moment using a Welford update;
- population and sample variance;
- paired sample/population covariance;
- ordinary least-squares simple linear regression with slope, intercept, R-squared, residual sum of squares and residual variance when degrees of freedom permit;
- a compact descriptive summary with count, mean, population/sample variance and extrema.

Statistics use approximate numeric arithmetic even when integer-valued input arrays are accepted. The API does not infer a probability distribution and does not implement p-values, confidence intervals, hypothesis tests, robust statistics, multivariate regression or general optimization.

## Verification

The Scientific Studio workflow parses both new modules and executes the expanded scientific_studio_smoke.rpr against the repository's pinned Reaper compatibility runtime. Smoke assertions check expected CSR matrix-vector results, density, sparse add/scale, dense conversion round trips, Welford moments and a known linear-regression fixture.

A green workflow establishes that these source paths pass the committed parser/runtime checks. It does not establish MATLAB parity, native AOT support, large-matrix performance or mathematical proof status.


## Adaptive ODE v1

The module platform/reaper/adaptive_ode_engine.rpr implements a scalar Dormand-Prince 5(4) embedded Runge-Kutta method. It estimates local error from the fifth- and fourth-order solutions, accepts/rejects a step against absolute-plus-relative tolerance, adjusts the next step within a bounded factor, and reports accepted/rejected step counts, trajectory, convergence state and final error estimate.

The solver is limited to scalar state variables and forward-time integration. Vector systems, event detection, dense output, stiff solvers, Jacobian handling, mass matrices and PDE discretizations are not implemented. Its current Reaper list-backed execution path is a correctness reference, not a high-performance solver backend.

## Bounded optimization v1

The module platform/reaper/optimization_engine.rpr implements golden-section minimization for a finite unimodal scalar objective on a caller-supplied closed interval. It validates bounds and objective samples, obeys an iteration limit and returns the minimizer, objective value, convergence flag, iteration count and final bracket.

The routine does not search for a valid unimodal bracket. Multidimensional, constrained, stochastic, gradient-based, derivative-free population and nonsmooth optimization remain unimplemented.

The expanded smoke program checks y'=y over [0,1] against exp(1), verifies that an over-large initial step is rejected, and minimizes (x-2)^2 on [0,5]. These tests are executed by the pinned Reaper workflow; until the workflow completes, these modules remain added-unverified.
