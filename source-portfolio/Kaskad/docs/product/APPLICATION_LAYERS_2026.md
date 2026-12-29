# Kaskad Workbench — Application Layers 2026

**Scope:** make Kaskad a coherent research environment for exact K3 computation and mathematical evidence, without confusing finite computation with proof.

## User-facing research layers

1. **Research Home.** Recent workspaces, open claims, proof obligations, unfinished experiments, saved searches and publication status.
2. **Foundation Navigator.** Canonical definitions, assumptions, notation, glossary and dependency links. Every term points to its versioned source.
3. **K3 Inspector.** Exact value entry, parsing, normalization, arithmetic, comparison, positional decomposition, boundary exploration and round-trip explanation.
4. **Claim Ledger.** Typed claim records, dependencies, assumptions, status history, reviewer notes and source evidence.
5. **Proof Desk.** Proof obligations, lemma graph, discharged/open/refuted states, derivation notes and a review checklist. An unresolved obligation remains unresolved.
6. **Finite Lab.** Bounded enumeration, parameter sweeps, reproducible experiment templates, progress/cancellation, result tables and counterexample export.
7. **Counterexample Atlas.** Search and compare known counterexamples, failed conditions, boundary cases and scope limitations.
8. **Publication Press.** Build a reader-facing edition from selected reviewed records, generate notation indexes, references and a provenance manifest.
9. **Research Archive.** Versioned workspaces, source snapshots, reproducibility receipts, export and restore.

## Research objects

Versioned definition, assumption, claim, proof obligation, derivation, counterexample, experiment, computation receipt, source reference and publication edition. Computation receipts capture algorithm version, bounds, arithmetic model, input, command, output hash and runtime environment.

## Trust and evidence model

Every statement has one explicit state: definition, conjecture, proved, refuted, conditional, finite computationally verified or open. A finite search establishes only the inspected finite domain. Never silently promote a claim when an experiment passes. Exact arithmetic and notation remain stable across CLI, Python reference package, native tools and website.

## End-to-end workflows

- Explore a definition → open dependent claims → inspect assumptions → save a cited research note.
- Run a finite experiment → review bounds → inspect counterexamples → attach receipt → update claim evidence without changing proof status automatically.
- Prepare publication → select reviewed material → validate references and notation → build edition → preserve source manifest.

## Finish requirements

Support exact parsing, round-trip and boundary tests, deterministic experiments, cancelled-run records, citation integrity, publication reproducibility, search and accessible mathematical notation. Every result is exportable and inspectable without a cloud account.

**Definition of complete:** the Workbench takes a researcher from foundations through exact finite computation to a traceable publication, while preserving the distinction between evidence and proof.