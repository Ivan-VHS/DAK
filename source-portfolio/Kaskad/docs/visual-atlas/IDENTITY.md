# Kaskad — Identity Profile

## Product truth
Kaskad is a **mathematical research repository for the K3 positional system**. It keeps definitions, claims, proof obligations, exact finite computation and reader-facing publications connected. Its Python package provides an exact reference implementation for finite K3 operations; native C tools and the static research website are separate surfaces.

## Visual identity: Proof Cartography
- **Metaphor:** a field atlas for mathematical research: definitions are the terrain, claims are marked locations, proof obligations are routes, and counterexamples mark boundaries.
- **Palette:** Archive Ivory `#F2EEDF`; Forest Ink `#23483D`; Sage `#91A97C`; Copper Note `#9B6546`; Graphite `#29332D`.
- **Geometry:** stepped positional columns, map contours, proof paths, margin annotations and ruled paper.
- **Typography:** readable book serif for research titles and explanatory prose; monospaced notation for base values, identifiers and reproducible computation.
- **Graphic signature:** a three-tier positional step and a branching proof route. This identity belongs only to Kaskad.

## Verified research map
- **Mathematical subject:** K3 positional system with radix `B = 1000 = 10^3`.
- **Research path:** Foundations → Definitions → Claims → Proof Obligations → Proofs / Counterexamples → Reproducible Computation → Publication.
- **Evidence separation:** exact finite computations are represented as computations; they are not promoted to proofs of conjectures.
- **Repository areas present:** `book/`, `formal/`, `research/`, `src/`, `tests/`, `native/`, `tools/`, `scripts/`, `site/`, `assets/`, `docs/`.
- **Named tools:** `scripts/validate-foundation.mjs`, `scripts/validate-framework-mathematics.mjs`, `scripts/validate_k3_claim_graph.py`.
- **Workflow files present:** `ci.yml`, `book-preflight.yml`, `foundation-validation.yml`, `framework-mathematics-validation.yml`, `k3-claim-graph.yml`, `k3-contract-validation.yml`.

## Accuracy boundaries
- The repository contains claims with differing epistemic states; this profile does not imply that all claims are proved.
- Finite calculations and implementation traces are not treated as general mathematical proofs.
- Workflow files are shown as configured automation, not as successful recent runs.
- No theorem count, proof-completion percentage, test count or coverage figure is asserted.

## Asset isolation
Use the archive-ivory/forest/sage/copper palette, serif editorial voice and cartographic proof notation only in Kaskad. Do not reuse the atlas, map paths or step geometry in another repository.

## Evidence reviewed
`README.md`, `ARCHITECTURE.md`, `CONTROL_CENTER.md`, repository tree on `main`, and the listed workflow paths. Default branch: `main`.
