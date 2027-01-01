# Kaskad — Ecosystem Boundary Contract

**Status:** architectural boundary policy, 2026-12-16. This document defines the research-domain boundary; it does not promote computational evidence into a general proof.

## Product responsibility

Kaskad owns the K3 positional system research environment: canonical notation and definitions, formal claims, proof obligations, exact finite computation, counterexamples, reproducible research records, and reader-facing publications.

## Kaskad owns

- Canonical K3 notation, definitions, assumptions, and dependency order.
- Stable claim identifiers, claim status, prerequisites, and proof obligations.
- Human-readable derivations and machine-checkable proof artifacts within the supported formal scope.
- Exact finite enumeration, computational experiments, counterexample records, and reproducibility receipts.
- Publication sources generated from reviewed and traceable research material.

## Kaskad does not own

- General-purpose language/compiler semantics — Reaper owns those.
- Decision and evidence workflows for general project/business decisions — Ynifed owns those; Kaskad retains mathematical proof/evidence specific to K3 claims.
- Operating-system, device, or desktop runtime services — DAK owns those.
- Processor benchmarking — Pytyliki owns that domain.
- Tasks, memos, and reminders — MEMENTO owns those.
- Martial-arts curriculum and practice guidance — Kungen owns that domain.

## Epistemic and evidence boundaries

1. Definitions, axioms/assumptions, conjectures, proved claims, refuted claims, conditional claims, and open obligations must be labelled separately.
2. Finite computation verifies only the enumerated finite domain; it is not by itself proof of a universal statement.
3. Every computational receipt records the exact input range, algorithm/version, parameters, tool/build identity, and reproducibility information.
4. Counterexamples are first-class results and must remain linked to the exact claim they refute or restrict.
5. A publication must not silently strengthen, generalize, or detach a claim from its assumptions and proof status.

## Approved integration boundaries

| Peer | Permitted exchange | Ownership rule |
|---|---|---|
| Reaper | Optional language tooling or verified computation adapters | Reaper owns language semantics; Kaskad owns K3 definitions and claims |
| Pytyliki | Optional benchmark evidence for computational workload performance | Performance does not establish mathematical validity |
| Ynifed | Links to research decisions, review records, and evidence provenance | Ynifed owns general decision records; Kaskad owns mathematical claims |
| DAK | Supported host/runtime packaging and application interfaces | DAK owns platform services; Kaskad owns research state |

These are permitted directions, not claims that all adapters are implemented.

## Cross-repository change gates

A shared feature must preserve source provenance, claim status, notation/version compatibility, and reproducibility. External code may assist computation but cannot silently become the authority for K3 definitions or proof conclusions.

## Change acceptance

A cross-project change is ready only when mathematical ownership is explicit, assumptions and claim status remain visible, computation is reproducible, counterexamples remain traceable, and no benchmark or finite experiment is presented as a general proof.
