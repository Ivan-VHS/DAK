# Kaskad

<p align="center"><strong>Mathematical research corpus and K3 positional system.</strong></p>
<p align="center">[English](README.en.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/kaskad-live-site.png" alt="Kaskad research website preview" width="100%"></p>

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/Kaskad@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

Kaskad organizes mathematical research into traceable definitions, assumptions, claims, proofs, counterexamples, and reproducible computational evidence. It also develops the K3 positional notation and supporting tools.

## Highlights

- Structured research records with stable identifiers and dependencies.
- Explicit separation of assumptions, claims, proof material, and counterexamples.
- Exact-arithmetic and finite-computation support where applicable.
- Reader-facing research publications and a browsable project site.

## K3 module index

- [K3 reference vectors](docs/K3_REFERENCE_VECTORS.json)
- [Original Cascade formulas](docs/K3_ORIGINAL_CASCADE_FORMULAS.md)
- [Biprime geometry and carry law](docs/K3_BIPRIME_GEOMETRY_AND_CARRY_LAW.md)
- [Composite radix arithmetic](docs/K3_COMPOSITE_RADIX_ARITHMETIC.md)
- [Scientific consolidation](docs/K3_SCIENTIFIC_CONSOLIDATION.md)
- [Claim registry](docs/K3_CLAIM_REGISTRY.json)

## Preview the site

~~~sh
python -m http.server 8080 --directory site
~~~

Then open http://localhost:8080.

## Research integrity

A computation can check a finite case or support an observation; it does not replace a mathematical proof. Conjectures, estimates, and proven results retain distinct statuses.

**Explore:** [Research corpus](book/) · [Documentation](docs/) · [K3 package](https://pypi.org/project/kaskad-k3/) · [Documentation standard](docs/SCIENTIFIC_MATHEMATICAL_DOCUMENTATION_STANDARD.md) · [Institute charter](docs/KASKAD_INSTITUTE_CHARTER.md) · [Releases](https://github.com/Ivan-VHS/Kaskad/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Reaper research-integrity integration

[reaper-ops/research_integrity.rpr](reaper-ops/research_integrity.rpr) · [Integration contract](reaper-ops/README.md)

Checks claim/evidence links, research graph references and reproducibility records without promoting computation to proof.
