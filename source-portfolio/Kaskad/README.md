# Kaskad

<p align="center"><strong>Mathematical research corpus and K3 positional system.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/kaskad-live-site.png" alt="Kaskad research website preview" width="100%"></p>

## Overview

Kaskad organizes mathematical research into traceable definitions, assumptions, claims, proofs, counterexamples, and reproducible computational evidence. It also develops the K3 positional notation and supporting tools.

## Highlights

- Structured research records with stable identifiers and dependencies.
- Explicit separation of assumptions, claims, proof material, and counterexamples.
- Exact-arithmetic and finite-computation support where applicable.
- Reader-facing research publications and a browsable project site.

## Preview the site

~~~sh
python -m http.server 8080 --directory site
~~~

Then open http://localhost:8080.

## Research integrity

A computation can check a finite case or support an observation; it does not replace a mathematical proof. Conjectures, estimates, and proven results retain distinct statuses.

**Explore:** [Research corpus](book/) · [Documentation](docs/) · [K3 package](https://pypi.org/project/kaskad-k3/) · [Releases](https://github.com/Ivan-VHS/Kaskad/releases) · [License](LICENSE)
