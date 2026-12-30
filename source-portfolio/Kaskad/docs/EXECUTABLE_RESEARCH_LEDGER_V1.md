# Executable research ledger v1

**State:** source and tests are committed to the LCO/CP/DN integration branch; CI and external scientific review are distinct gates.

## Implementation

`src/kaskad_k3/research_ledger.py` provides a deterministic, in-memory event-sourced research registry:

- hypotheses have explicit scope, status and review revision;
- evidence links a claim to an opaque source reference, source SHA-256, method, observation time, measurement state and uncertainty;
- evidence can support, contradict or contextualize a hypothesis;
- adding evidence never automatically promotes a claim to reviewed or proven;
- SASV sample assessments are explicitly scoped to research-sample quality;
- snapshots carry an integrity hash and event-chain verification detects mutation.

## Usage

```python
from kaskad_k3.research_ledger import ResearchLedger

ledger = ResearchLedger()
ledger.add_hypothesis(
    "water-phase-marker",
    "A proposed marker is correlated with the measured sample series.",
    "protocol:sasv-screen",
    created_at_utc="2026-12-05T10:00:00Z",
)
ledger.add_evidence(
    "evidence-001",
    "water-phase-marker",
    relation="supports",
    source_ref="dataset-opaque-ref",
    source_sha256="a" * 64,
    method_ref="assay-method-v1",
    observed_at_utc="2026-12-05T10:15:00Z",
    measurement_state="measured",
)
assert ledger.verify_chain()
snapshot = ledger.snapshot()
```

Import from an installed Kaskad package or run tests with the project source directory on `PYTHONPATH`.

## Verification

```sh
PYTHONPATH=src python -m unittest tests.test_research_ledger -v
```

## Limits

This is a research evidence registry, not a proof assistant, laboratory instrument controller, medical record system or automated theory-validation engine. The in-memory implementation is a first vertical slice; durable storage, independent review workflow, schema export and multi-user concurrency remain separate milestones. A computational or sample-level PASS does not establish a new physical phase, biological effect or clinical permission.
