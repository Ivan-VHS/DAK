# Contributing to KUNGEN

## Editorial and safety boundaries

Distinguish sourced historical information, established terminology, personal observations and original proposals. Do not present unverified techniques, lineage claims or training outcomes as established fact. Safety guidance must remain conservative and must not encourage unsupervised hazardous practice.

## Local verification

Install the documented requirements and run the same strict checks used by CI:

```sh
python -m pip install -r requirements.txt
python tools/validate_governance.py
mkdocs build --strict
python tools/build_offline.py
```

## Pull requests

Describe the affected learning or reference material, source changes, safety implications and validation evidence. Keep navigation synchronized with page additions and removals. Respect image and source licenses; do not commit generated site output, secrets, personal training records or unrelated assets.
