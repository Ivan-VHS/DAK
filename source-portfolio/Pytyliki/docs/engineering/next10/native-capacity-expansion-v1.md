# NEXT-10 — Pytyliki native mechanism capacity expansion

**Repository:** Ivan-VHS/Pytyliki  
**Status:** In progress; delivery is through a reviewable pull request.  
**Scope:** Remove arbitrary implementation ceilings where native representation and resource availability can safely define capacity. Preserve protocol, ABI, memory-safety and security boundaries.

| Stage | Outcome / dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Remove fixed caps from the typed hardware resource catalogue. | New C regression model exceeds each former collection count. | Validation cost grows with pairwise duplicate/overlap checks; optimize only with equivalent evidence. | High | Implemented; CI blocked by existing build failures |
| 2 | Remove fixed job, worker and round maxima from processor scheduling plans. | RPR validations accept values beyond 64 workers, 65,536 jobs and 4,096 rounds. | Actual OS process/thread creation remains a separate backend capability. | High | Implemented; CI pending |
| 3 | Remove arbitrary 1 TiB and one-million-generation planning maxima. | Memory plan accepts non-negative integral native-range inputs. | Caller-provided budget comparison remains; generation fields retain their declared type. | High | Implemented; CI pending |
| 4 | Compile and run the focused typed resource test independently of the broken umbrella target. | A clean C11 target run proves >legacy-count validation. | Current CLI/test targets fail before the changed target because baseline headers and CLI definitions are broken. | Medium | Blocked by baseline build failures |
| 5 | Optimize duplicate/reference validation for large models. | Large synthetic profiles show scalable validation time. | Preserve deterministic error precedence and complete duplicate checks. | Medium | Predicted |
| 6 | Audit all native allocation/count pairs for checked multiplication and additive overflow. | Boundary/fuzz tests reject arithmetic overflow and OOM cleanly. | Some bootstrap/host paths have distinct allocator contracts. | Medium | Predicted |
| 7 | Replace fixed-width handle/index fields only through a versioned ABI migration when justified. | Contract tests prove old/new handle interoperability or an intentional major-version boundary. | Do not silently widen ABI fields. | Medium | Predicted |
| 8 | Verify Reaper-to-Pytyliki capacity contracts on both sides. | Cross-repo fixtures agree on count widths, error statuses and budget semantics. | Language surfaces remain partial; C11 is currently bootstrap compatibility. | Medium | Predicted |
| 9 | Exercise large model validation under sanitizers and fuzzing. | ASan/UBSan and deterministic randomized fixtures pass. | Baseline CMake/CLI failures must be separated from resource target outcome. | Medium | Predicted |
| 10 | Publish a source-of-truth capacity matrix for Pytyliki and its delegates. | Every remaining cap is linked to ABI, hardware, threat model or product policy. | Do not advertise universal unbounded capacity. | High | Predicted |

## Known / Inferred / Unknown

- Known: the hardware resource model uses pointer/count pairs with size_t counts and fixed maxima in the validator; memory and scheduler planning also used arbitrary numeric ceilings.
- Inferred: the six resource catalog constants and planner maxima are not part of the hardware address width or ABI field representation.
- Unknown: independent CI validation for the narrow resource target; repository-wide CI currently encounters unrelated existing `src/cli.c`/header errors.

## Safety boundary

Capacity grows only up to the representable range of the owning ABI or data structure and successful allocation. Checked arithmetic, allocator failure handling, ownership, stale-handle validation, address-width checks, input-validation budgets and protocol/version constraints remain. A removed arbitrary ceiling is not a promise of infinite memory or hardware capacity.
