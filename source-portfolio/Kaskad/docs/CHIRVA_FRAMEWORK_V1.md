# Chirva Framework v1

**Repository:** Kaskad  
**Package:** `kaskad_chirva`  
**Status:** initial Python reference implementation  
**Owner:** Kaskad scientific-computing platform

## Purpose

Chirva is a bounded, deterministic framework for constructing and inspecting layered directed structures. It is intended for scientific workflows that need repeatable dependency graphs, staged models, process topologies and simulation inputs.

Chirva is deliberately separate from `kaskad_k3`: it does not alter the canonical K3 arithmetic package, notation or research claims.

## Core API

- `generate_structure(layer_sizes, seed, profile, extra_edge_ratio)` creates stable node identifiers and a reproducible directed structure.
- `validate_structure(structure, profile)` checks schema, identity uniqueness, endpoints, edge kinds, graph budgets, degree budgets, connectivity and cycles.
- `structure_metrics(structure, profile)` reports node/edge counts, components, density, layer depth and longest path.

A `StructureProfile` makes node, edge and degree limits explicit. The generator uses a local seeded random generator; it does not mutate global random state and has no network, filesystem or process side effects.

## Invariants

1. Every generated node has a stable identifier and a non-negative layer.
2. Generated edges are directed forward through the deterministic construction order.
3. The connected profile includes a forward chain; optional edges add structure without bypassing budgets.
4. Cycles, dangling endpoints, duplicate pairs and unsupported edge kinds fail validation.
5. An invalid structure cannot be measured through the metrics API.

## Current boundary

Chirva is a graph-structure reference engine, not a general workflow scheduler, proof engine, solver, distributed graph database or native GPU runtime. It does not execute graph nodes. Scientific validity still depends on domain assumptions, independent mathematical review and experiment evidence. The package must not be described as proving a theorem merely because validation passes.

## Verification

Run:

```sh
PYTHONPATH=src python -m unittest discover -s tests -p test_chirva.py -v
```

The full Kaskad CI workflow also discovers the tests through `unittest discover -s tests`.
