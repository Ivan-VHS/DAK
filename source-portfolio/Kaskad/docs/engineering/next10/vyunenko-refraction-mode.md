# NEXT-10 — K3 refraction mode

**Task:** Add a mathematically bounded refraction mode for rays and propagation vectors to the canonical Vyunenko Theory.
**Branch:** `docs/vyunenko-refraction-mode`
**Base:** `main`
**Scope:** Documentation-only mathematical extension. No changes to K3 radix, coefficient domains, arithmetic, parsing, or runtime.

## Known / Inferred / Unknown

- **Known:** The canonical source is `docs/VYUNENKO_THEORY.md` (updated on this branch to version 0.9.0); K3 uses `B=1000` and discrete coefficient vectors. The source explicitly separates positional representation from other mathematical semantics. `docs/README.md` and `docs/INDEX.md` are navigation sources.
- **Inferred:** “Refraction of rays/vectors” is intended as a geometric/physical propagation model attached to the theory, not a change to positional arithmetic.
- **Unknown:** No concrete media, material parameters, experimental measurements, absorption model, or anisotropic dispersion surface were supplied. The core derivation therefore uses a smooth interface and lossless isotropic media; anisotropy is a separately conditioned extension.

## Ten-stage forecast

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect canonical theory, repository rules, navigation, and active PR state | Required before a research edit | Source paths, version, mathematical boundary, and branch base are verified | Avoid colliding with open PR work; use isolated branch | High | Verified |
| 2 | Define typed geometric and optical objects; separate K3 coefficient vectors from spatial vectors | Prevent category errors | Every symbol has a type, domain, and physical meaning | If an object cannot be typed, leave it outside the operator | High | Verified |
| 3 | Derive the isotropic interface operator from tangential wave-vector matching | Core requested rule | Formula for the transmitted unit direction follows algebraically | State smooth-interface and fixed-frequency assumptions | High | Verified |
| 4 | Prove the real-solution / critical-angle / total-internal-reflection criterion | Core requested conditions | Necessary-and-sufficient discriminant condition with strict, equality, and negative cases | Distinguish propagating transmission from a grazing limit | High | Verified |
| 5 | Formulate a bounded anisotropic extension using the dispersion surface and group velocity | “Vector” generalization | Real normal wave-number root plus outward group velocity is stated as the mode criterion | Multiple roots imply multiple modes; absorbing media excluded from the real-root criterion | Medium | Verified |
| 6 | Record boundary intersection, normal incidence, equal-index, and failure cases | Close logical gaps | At least one counterexample / degenerate case for each boundary regime | Avoid claiming every arbitrary vector physically refracts | High | Verified |
| 7 | Write the dedicated K3-RF mathematical module with definitions, propositions, proofs, examples, and claim statuses | Primary research artifact | Self-contained document with no hidden assumptions | Mark the applied model as an extension, not a new K3 axiom | High | Verified |
| 8 | Integrate the module into the canonical theory and research navigation | Make it part of the maintained corpus | Main theory, index, and docs README link to one normative module | No duplicate competing derivation | High | Verified |
| 9 | Validate equations, examples, notation, internal links, and document boundaries | Mathematical/documentary quality gate | Symbolic checks and link/heading checks pass; no unsupported novelty claims | Report any unverified physical assumptions explicitly | High | Verified |
| 10 | Review diff, commit on the task branch, and open a focused PR | Deliver reviewable change | PR contains only the forecast and relevant theory/navigation files | Do not merge into main without review | High | In progress |

## Mathematical contract selected for this task

For a smooth interface with unit normal (mathbf n) directed from medium 1 to medium 2, a unit incident direction (mathbf s_1), and positive refractive indices (n_1,n_2), define
[
mathbf s_{1parallel}=mathbf s_1-(mathbf s_1cdotmathbf n)mathbf n,
qquad
chi=n_2^2-n_1^2|mathbf s_{1parallel}|^2.
]
A strictly transmitted propagating ray exists in the lossless isotropic model exactly when (chi>0), with
[
mathbf s_2=rac{n_1}{n_2}mathbf s_{1parallel}
+rac{sqrt{chi}}{n_2}mathbf n.
]
The equality case is grazing/critical; (chi<0) has no real transmitted direction and gives total internal reflection in this model. The anisotropic criterion is stated separately through real roots of the dispersion relation and outward group velocity.

## Evidence and limits

This is a mathematical derivation of a standard interface-matching model, not a claim of new physical law, experimental validation, or priority. K3's positional evaluation remains untouched. Any mapping from a K3 object to a physical vector must be explicit, typed, and dimensionally valid.


## Verification evidence

- Canonical theory version line is 0.9.0 and the new Part XXIX is present.
- The dedicated module contains the interface geometry, tangential phase-matching derivation, K3-RF-C01, theorem K3-RF-T01, ray operator, anisotropic criterion, examples, uncertainty handling, and explicit limits.
- `docs/INDEX.md` and `docs/README.md` each link the dedicated normative module.
- Branch comparison against `main` reports five changed paths before this forecast refresh: the theory, dedicated module, two navigation files, and this task forecast; no unrelated source/runtime changes.
- Numerical example checks (IEEE-754 evaluation): case 1 `chi=2`, `theta2=19.4712206345 deg`; case 2 `chi=-0.125`, critical angle `41.8103148958 deg`; critical-angle substitution yields `chi=0`.
- These computations check the inserted examples only. They are not independent experimental validation or a formal proof assistant check. The proof is included in the text and is stated only under the declared isotropic, lossless assumptions.
