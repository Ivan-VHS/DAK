# DIND Reaper operations

`delivery_integrity.rpr` checks shot order and continuity handoffs, validates provenance-bearing artifact receipts, and produces a final-delivery gate.

A plan or provider submission is not a rendered master. Receipts must identify an artifact digest, verified status, provider and approval record. Final master acceptance still requires review. Audio DSP and mixing remain delegated to VentuSample; DIND only carries the production plan and delivery handoff.

Run from the repository root:

```sh
python -m reaper --check reaper-ops/delivery_integrity.rpr
python -m reaper reaper-ops/test_delivery_integrity.rpr
```
