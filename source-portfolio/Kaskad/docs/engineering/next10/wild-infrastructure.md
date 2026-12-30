# Wild Infrastructure — Kaskad NEXT-10

**Scope:** mathematical/research evidence envelopes for externally produced observations. Kaskad remains mathematics-first and documentation-first; no hardware daemon, application backend or theorem mutation is introduced.

## Known / Inferred / Unknown
- **Known:** Kaskad distinguishes proofs, hypotheses, counterexamples and computational evidence; finite computation does not establish a theorem.
- **Inferred:** infrastructure observations can be represented with explicit provenance, units, uncertainty and epistemic class.
- **Unknown:** target datasets, accepted measurement standards, scientific calibration sources and any future formal model connecting observations to a theory.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Define observation envelope and epistemic classes | Existing computational evidence schema | Valid/invalid status fixtures | Avoid overlap with existing canonical evidence schema | High | In progress |
| 2 | Add JSON Schema and RPR validator | Stage 1 | Schema and runtime conformance | Validator is not truth certification | High | Ready |
| 3 | Add units and uncertainty conventions | Measurement domain selection | Unit/precision table | Avoid unsupported conversions | Medium | Predicted |
| 4 | Add source revision and provenance linking | Stage 1 | Trace back to immutable source | Source authentication unresolved | Medium | Predicted |
| 5 | Add reproducible data import profile | Stage 3 | Stable import vectors | Third-party formats unknown | Low | Predicted |
| 6 | Add computational-evidence adapter | Stage 4 | Existing envelope parity | Must remain computational, not proof | Medium | Predicted |
| 7 | Define optional mathematical model passport | Formal model exists | Assumptions and domain recorded | No model selected | Low | Predicted |
| 8 | Independently review any derived claim | Stage 7 | Review record and counterexamples | Research review cannot be automated fully | Low | Predicted |
| 9 | Add publication/export profile | Stable evidence | Provenance survives export | Editorial formats unknown | Medium | Predicted |
| 10 | Reconcile new observations with claim registry only by review | Stages 7–9 | Reviewed explicit cross-reference | Never mutate claim status automatically | Low | Predicted |

The typed evidence envelope, validator and conformance fixtures are on the feature branch. No scientific claim, theorem or proof has been changed.
