# NEXT-10 — VentuSample Sonic Language and offline render integration

## Known / Inferred / Unknown

- **Known:** Sonic Language v1 currently defines twenty exact labels and their roles in JSON plus a schema; docs explicitly describe it as metadata only.
- **Known:** numeric genre profiles and offline rendering remain authoritative; DSP stays in the existing C++20 domain implementation until native parity is proved.
- **Inferred:** deterministic exact descriptor parsing can validate metadata without secretly turning prose into renderer controls.
- **Unknown:** there is no established prompt-to-preset or free-form Sonic parser contract, and this increment does not create one.

## Ten stages

| # | Stage / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect vocabulary JSON, schema, genre profile and offline render boundary | Twenty labels and roles match source docs | JSON source drift; compare before merge | High | Verified |
| 2 | Freeze exact-match grammar and non-inference rule | No fuzzy aliases or hidden numeric control mapping | Product expectation may imply NLP; keep separate version | High | Verified |
| 3 | Implement identifier lookup, record parser and set validator | Exact and malformed records are distinguished | Reaper import/strings support; run fixture | Medium | In progress |
| 4 | Test all roles, unknown labels and duplicate identifiers | Positive/negative conformance tests pass | Tests may need external Reaper host | Medium | Ready |
| 5 | Connect validated descriptors to project/preset metadata | Existing schema and preset versions unchanged | Renderer integration requires explicit data contract | Medium | Predicted |
| 6 | Add explicit user-authored mapping to existing genre controls | Mapping is deterministic and inspectable | Never infer culture or numeric render controls from descriptors | Low | Predicted |
| 7 | Preserve provenance for descriptors and source assets | Stable source IDs/hashes in render report | Metadata loss across preset import/export | Medium | Predicted |
| 8 | Add offline render golden fixtures | Waveform/report outputs remain deterministic | Audio backend version differences | Medium | Predicted |
| 9 | Profile DSP kernels and memory traffic | Reproducible benchmark across target sample rates | C++/Pytyliki parity not yet proven | Low | Predicted |
| 10 | Re-evaluate C++ domain exception against Pytyliki parity gate | Numerical, audio and export tests agree before migration | No premature language migration | Low | Predicted |

## Boundary

The parser accepts only an exact identifier, canonical label and role. It does not parse natural-language prompts, infer provenance or modify renderer/DSP parameters. This keeps the v1 vocabulary metadata-only as specified.
