---
applyTo: "**/*.py,**/*.js,**/*.css,**/*.html,**/*.sh"
---

# Kungen — language-aware editorial and safety harness

Read `AGENTS.md`, `COMPETITIVE_READINESS.md`, relevant methodology, source credits and safety documents before editing.

## Language ownership and rules

- **Python (`.py`)** owns content/governance validation and offline handbook tooling. Validate source records and schema references; do not silently normalize or invent provenance.
- **JavaScript (`.js`)** is limited to the handbook and reader experience. Preserve accessible navigation and progressive enhancement; do not make essential safety information depend on client-side scripting.
- **CSS/HTML** are presentation. Preserve accessible contrast, keyboard navigation, responsive layouts, reduced motion and visible captions/source credits. Do not alter image evidence merely to improve visual polish.
- **Shell (`.sh`)** is build glue; keep output deterministic and do not fetch unreviewed content during release builds.

## Evidence and safety review

- Distinguish established karate terminology, sourced descriptions, personal practice notes and original teaching proposals.
- Do not present the repository as a federation, lineage certification or official grading standard.
- Training recommendations must retain appropriate beginner limits, injury cautions and the boundary between solo practice and supervised partner work.
- Keep real-photo provenance, source URLs and licences attached. Never fabricate technique photographs or historical claims.
- Run `python tools/validate_governance.py`, `mkdocs build --strict` and the offline handbook build when relevant. Run JavaScript/CSS checks only when an actual configured tool exists.
- Avoid clinical or medical claims. Escalate uncertain safety guidance to qualified instruction.