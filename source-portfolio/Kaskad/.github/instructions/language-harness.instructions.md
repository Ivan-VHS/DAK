---
applyTo: "**/*.py,**/*.c,**/*.h,**/*.rpr,**/*.swift,**/*.sh,**/*.mjs,**/*.js,**/*.html,**/*.css,**/*.qss,**/*.s,**/*.asm"
---

# Kaskad — language-aware research harness

Read `AGENTS.md`, `.github/copilot-instructions.md`, canonical definitions, proof obligations and source crosswalks before editing.

## Language ownership and rules

- **Python (`.py`)** is the exact reference implementation and research tooling. Prefer integer/rational arithmetic where the definition requires exactness; never silently introduce floating-point approximation.
- **Reaper (`.rpr`)** expresses shared application/query policy and cross-project orchestration. Mathematical semantics remain defined by Kaskad's canonical research specifications.
- **C (`.c`, `.h`)** provides bounded native support. Preserve exact numeric ranges, endianness, parsing semantics and overflow behavior; prove equivalence with reference fixtures.
- **Swift (`.swift`)** and **JavaScript/MJS (`.js`, `.mjs`)** are client/presentation surfaces; they must not independently redefine arithmetic or claim proof verification without a checked contract.
- **Shell (`.sh`)** is reproducible build/research glue only. Preserve source hashes, tool versions and input provenance.
- **HTML/CSS/QSS** present research and workbench views. Label conjectures, computational evidence, written arguments and formal verification distinctly.
- **Assembly (`.s`, `.asm`)** may only optimize a proven primitive after the reference behavior and ABI are fixed; retain a portable tested fallback.

## Research evaluation gates

- Every mathematical change must state its definitions, assumptions, domain, quantifiers and boundary conditions.
- Add counterexample and property tests for implementation changes. Exact finite computation is not a proof of a universal statement.
- Record the source, version, parameters and hashes for computational evidence.
- Keep theorem status, conjecture status, implementation status and external review as separate fields.
- Run Python unit/property tests, native CMake/CTest checks, and the existing language/package validation for any affected adapter.
- Never manufacture a proof, source attribution, independent review or verification result.