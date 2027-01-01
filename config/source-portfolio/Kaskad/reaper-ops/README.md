# Kaskad Reaper research operations

`research_integrity.rpr` validates claim-to-evidence references, missing research-graph edges and reproducibility records for finite computations. A result marked `proven` needs an explicit proof evidence record; a computation record is not treated as proof.

The module does not infer correctness, resolve conjectures, or promote an observation into a theorem. Mathematical status remains controlled by the research corpus and its review process.

Run from the repository root:

```sh
python -m reaper --check reaper-ops/research_integrity.rpr
python -m reaper reaper-ops/test_research_integrity.rpr
```
