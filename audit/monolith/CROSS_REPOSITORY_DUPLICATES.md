# Cross-repository exact duplicate audit

**Snapshot:** 2026-12-21, default branches `main`  
**Method:** complete, non-truncated recursive Git tree snapshots; exact Git blob SHA comparison.

## Measured scope

- Repositories: 10
- Files: 17,234
- Total tracked bytes: 121,102,484
- Exact duplicate groups in the ten trees: 1,219
- Exact duplicate groups crossing repository boundaries: 1,025
- File occurrences belonging to cross-repository duplicate groups: 2,937

## Classification by first occurrence path

- documentation-data-assets: 410 duplicate groups
- source-code: 457 duplicate groups
- governance-and-automation: 118 duplicate groups
- shared-design-assets: 40 duplicate groups

## High-frequency examples

### `LICENSE` — 13 identical copies / 6 repositories

- Blob SHA: `261eeb9e9f8b2b4b0d119366dda99c6fd7d35c64`
- Size: 11357 bytes
- `Ivan-VHS/DAK/mobile-dak/native/third_party/memento-rift/LICENSE`
- `Ivan-VHS/DAK/mobile-dak/native/third_party/pytyliki-k3/LICENSE`
- `Ivan-VHS/DAK/mora/apps/kontexa/LICENSE`
- `Ivan-VHS/DAK/native/reaper/UPSTREAM-LICENSE-APACHE-2.0.txt`
- `Ivan-VHS/DAK/projects/oplague/LICENSE`
- `Ivan-VHS/DAK/projects/reaper/LICENSE`
- `Ivan-VHS/DAK/projects/ventusample/LICENSE`
- `Ivan-VHS/Reaper/LICENSE`
- `Ivan-VHS/VentuSample/LICENSE`
- `Ivan-VHS/Pytyliki/licenses/Kaskad-APACHE-2.0.txt`
- `Ivan-VHS/Pytyliki/vendor/reaper_frontend/LICENSE`
- `Ivan-VHS/OPlague/LICENSE`
- `Ivan-VHS/Kaskad/LICENSE`

### `beelzebul.v1.json` — 10 identical copies / 5 repositories

- Blob SHA: `ad440814eda8f191af8d64ef5e8c9fdac7dd4e2a`
- Size: 39041 bytes
- `Ivan-VHS/DAK/projects/oplague/security/beelzebul.v1.json`
- `Ivan-VHS/DAK/projects/pytyliki/security/beelzebul.v1.json`
- `Ivan-VHS/DAK/projects/reaper/security/beelzebul.v1.json`
- `Ivan-VHS/DAK/projects/ventusample/security/beelzebul.v1.json`
- `Ivan-VHS/DAK/security/beelzebul.v1.json`
- `Ivan-VHS/Reaper/reaper/security/beelzebul.v1.json`
- `Ivan-VHS/Reaper/security/beelzebul.v1.json`
- `Ivan-VHS/VentuSample/security/beelzebul.v1.json`
- `Ivan-VHS/Pytyliki/security/beelzebul.v1.json`
- `Ivan-VHS/OPlague/security/beelzebul.v1.json`

### `atomic-quantum-functions.v1.json` — 10 identical copies / 5 repositories

- Blob SHA: `50521890a69ec02f92e0487cda25f6b7374f4ace`
- Size: 14968 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/atomic-quantum-functions.v1.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/atomic-quantum-functions.v1.json`
- `Ivan-VHS/DAK/projects/reaper/reaper/atomic_quantum_catalogue.v1.json`
- `Ivan-VHS/DAK/projects/reaper/schemas/atomic-quantum-functions.v1.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/atomic-quantum-functions.v1.json`
- `Ivan-VHS/Reaper/reaper/atomic_quantum_catalogue.v1.json`
- `Ivan-VHS/Reaper/schemas/atomic-quantum-functions.v1.json`
- `Ivan-VHS/VentuSample/schemas/atomic-quantum-functions.v1.json`
- `Ivan-VHS/Pytyliki/schemas/atomic-quantum-functions.v1.json`
- `Ivan-VHS/OPlague/schemas/atomic-quantum-functions.v1.json`

### `.gitignore` — 10 identical copies / 5 repositories

- Blob SHA: `30846059db13abcd29fe80cf0c62ac3a5825f872`
- Size: 10 bytes
- `Ivan-VHS/DAK/projects/oplague/.dakstory/.gitignore`
- `Ivan-VHS/DAK/projects/oplague/.duckstory/.gitignore`
- `Ivan-VHS/DAK/projects/pytyliki/.dakstory/.gitignore`
- `Ivan-VHS/DAK/projects/pytyliki/.duckstory/.gitignore`
- `Ivan-VHS/DAK/projects/ventusample/.dakstory/.gitignore`
- `Ivan-VHS/DAK/projects/ventusample/.duckstory/.gitignore`
- `Ivan-VHS/Reaper/.dakstory/.gitignore`
- `Ivan-VHS/VentuSample/.dakstory/.gitignore`
- `Ivan-VHS/Pytyliki/.dakstory/.gitignore`
- `Ivan-VHS/OPlague/.dakstory/.gitignore`

### `engineering-evolution.v1.json` — 9 identical copies / 5 repositories

- Blob SHA: `d63721fe476ad586a26c9d62b7133615bd1e8017`
- Size: 32501 bytes
- `Ivan-VHS/DAK/engineering-evolution.v1.json`
- `Ivan-VHS/DAK/projects/oplague/engineering-evolution.v1.json`
- `Ivan-VHS/DAK/projects/pytyliki/engineering-evolution.v1.json`
- `Ivan-VHS/DAK/projects/reaper/engineering-evolution.v1.json`
- `Ivan-VHS/DAK/projects/ventusample/engineering-evolution.v1.json`
- `Ivan-VHS/Reaper/engineering-evolution.v1.json`
- `Ivan-VHS/VentuSample/engineering-evolution.v1.json`
- `Ivan-VHS/Pytyliki/engineering-evolution.v1.json`
- `Ivan-VHS/OPlague/engineering-evolution.v1.json`

### `validate_system_capability_profile.py` — 9 identical copies / 5 repositories

- Blob SHA: `3690089ea35dcf1c7d0457eaa5a0f6665fb6e793`
- Size: 9431 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/projects/reaper/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/tools/validate_system_capability_profile.py`
- `Ivan-VHS/Reaper/tools/validate_system_capability_profile.py`
- `Ivan-VHS/VentuSample/tools/validate_system_capability_profile.py`
- `Ivan-VHS/Pytyliki/tools/validate_system_capability_profile.py`
- `Ivan-VHS/OPlague/tools/validate_system_capability_profile.py`

### `beelzebul.security.v1.schema.json` — 9 identical copies / 5 repositories

- Blob SHA: `6bc76c115a959699c06dee145ad5f4d0d6876435`
- Size: 5038 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/DAK/projects/reaper/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/DAK/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/Reaper/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/VentuSample/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/beelzebul.security.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/beelzebul.security.v1.schema.json`

### `engineering-evolution.v1.schema.json` — 9 identical copies / 5 repositories

- Blob SHA: `11d9c84a7d3e540164880fd94e0eaa0c048dc9df`
- Size: 4864 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/DAK/projects/reaper/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/DAK/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/Reaper/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/VentuSample/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/engineering-evolution.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/engineering-evolution.v1.schema.json`

### `ivan-vhs.report.v1.schema.json` — 9 identical copies / 5 repositories

- Blob SHA: `887342f4198daae4dd0290803969ea57402a4907`
- Size: 1886 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/DAK/projects/reaper/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/DAK/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/Reaper/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/VentuSample/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/ivan-vhs.report.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/ivan-vhs.report.v1.schema.json`

### `__main__.py` — 9 identical copies / 2 repositories

- Blob SHA: `eb53e2f31b2f703ad32ef64b8a41faa3e7d18e08`
- Size: 48 bytes
- `Ivan-VHS/DAK/DAK/__main__.py`
- `Ivan-VHS/DAK/dak/__main__.py`
- `Ivan-VHS/DAK/dak/component_fabric/__main__.py`
- `Ivan-VHS/DAK/projects/klipot/klipot/__main__.py`
- `Ivan-VHS/DAK/projects/reaper/reaper/__main__.py`
- `Ivan-VHS/DAK/tools/compat/dak/__main__.py`
- `Ivan-VHS/DAK/tools/compat/duckos/__main__.py`
- `Ivan-VHS/DAK/tools/src/dak_tools/__main__.py`
- `Ivan-VHS/Reaper/reaper/__main__.py`

### `RESOURCE_ALLOCATION_500_UAH.md` — 8 identical copies / 5 repositories

- Blob SHA: `98070cf61f28812caa894bf8b5c8f0af2227c131`
- Size: 15494 bytes
- `Ivan-VHS/DAK/projects/oplague/docs/RESOURCE_ALLOCATION_500_UAH.md`
- `Ivan-VHS/DAK/projects/pytyliki/docs/RESOURCE_ALLOCATION_500_UAH.md`
- `Ivan-VHS/DAK/projects/reaper/docs/RESOURCE_ALLOCATION_500_UAH.md`
- `Ivan-VHS/DAK/projects/ventusample/docs/RESOURCE_ALLOCATION_500_UAH.md`
- `Ivan-VHS/Reaper/docs/RESOURCE_ALLOCATION_500_UAH.md`
- `Ivan-VHS/VentuSample/docs/RESOURCE_ALLOCATION_500_UAH.md`
- `Ivan-VHS/Pytyliki/docs/RESOURCE_ALLOCATION_500_UAH.md`
- `Ivan-VHS/OPlague/docs/RESOURCE_ALLOCATION_500_UAH.md`

### `resource-allocation-500-uah.html` — 8 identical copies / 5 repositories

- Blob SHA: `13ff6bbc563929c96ee69c94dd18d1b1459d4e14`
- Size: 11556 bytes
- `Ivan-VHS/DAK/projects/oplague/docs/resource-allocation-500-uah.html`
- `Ivan-VHS/DAK/projects/pytyliki/docs/resource-allocation-500-uah.html`
- `Ivan-VHS/DAK/projects/reaper/docs/resource-allocation-500-uah.html`
- `Ivan-VHS/DAK/projects/ventusample/docs/resource-allocation-500-uah.html`
- `Ivan-VHS/Reaper/docs/resource-allocation-500-uah.html`
- `Ivan-VHS/VentuSample/docs/resource-allocation-500-uah.html`
- `Ivan-VHS/Pytyliki/docs/resource-allocation-500-uah.html`
- `Ivan-VHS/OPlague/docs/resource-allocation-500-uah.html`

### `resilience-policy.schema.json` — 8 identical copies / 5 repositories

- Blob SHA: `0c5a0ef70888aca3020417934d8cf1a8611f924d`
- Size: 9802 bytes
- `Ivan-VHS/DAK/projects/oplague/.architecture/resilience-policy.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/.architecture/resilience-policy.schema.json`
- `Ivan-VHS/DAK/projects/reaper/.architecture/resilience-policy.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/.architecture/resilience-policy.schema.json`
- `Ivan-VHS/Reaper/.architecture/resilience-policy.schema.json`
- `Ivan-VHS/VentuSample/.architecture/resilience-policy.schema.json`
- `Ivan-VHS/Pytyliki/.architecture/resilience-policy.schema.json`
- `Ivan-VHS/OPlague/.architecture/resilience-policy.schema.json`

### `validate_resilience_policy.py` — 8 identical copies / 5 repositories

- Blob SHA: `3a146abed24f654018595f79676ec6310d269ddc`
- Size: 8410 bytes
- `Ivan-VHS/DAK/projects/oplague/scripts/validate_resilience_policy.py`
- `Ivan-VHS/DAK/projects/pytyliki/scripts/validate_resilience_policy.py`
- `Ivan-VHS/DAK/projects/reaper/scripts/validate_resilience_policy.py`
- `Ivan-VHS/DAK/projects/ventusample/scripts/validate_resilience_policy.py`
- `Ivan-VHS/Reaper/scripts/validate_resilience_policy.py`
- `Ivan-VHS/VentuSample/scripts/validate_resilience_policy.py`
- `Ivan-VHS/Pytyliki/scripts/validate_resilience_policy.py`
- `Ivan-VHS/OPlague/scripts/validate_resilience_policy.py`

### `check_prose_quality.py` — 8 identical copies / 5 repositories

- Blob SHA: `aae5408f0ed930ae6895a80c7ffd941958de068f`
- Size: 4818 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/check_prose_quality.py`
- `Ivan-VHS/DAK/projects/reaper/tools/check_prose_quality.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/check_prose_quality.py`
- `Ivan-VHS/DAK/tools/check_prose_quality.py`
- `Ivan-VHS/Reaper/tools/check_prose_quality.py`
- `Ivan-VHS/VentuSample/tools/check_prose_quality.py`
- `Ivan-VHS/Pytyliki/tools/check_prose_quality.py`
- `Ivan-VHS/OPlague/tools/check_prose_quality.py`

### `test_quality_remediation.py` — 8 identical copies / 5 repositories

- Blob SHA: `f0c856098799d6a315259199b35b7acc68029ec9`
- Size: 3272 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_quality_remediation.py`
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_quality_remediation.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_quality_remediation.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_quality_remediation.py`
- `Ivan-VHS/Reaper/tests/test_quality_remediation.py`
- `Ivan-VHS/VentuSample/tests/test_quality_remediation.py`
- `Ivan-VHS/Pytyliki/tests/test_quality_remediation.py`
- `Ivan-VHS/OPlague/tests/test_quality_remediation.py`

### `atomic-quantum-functions.v1.schema.json` — 8 identical copies / 5 repositories

- Blob SHA: `797213ab672b95c7b7659cf8aa0d226dba5108ac`
- Size: 2829 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/atomic-quantum-functions.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/atomic-quantum-functions.v1.schema.json`
- `Ivan-VHS/DAK/projects/reaper/schemas/atomic-quantum-functions.v1.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/atomic-quantum-functions.v1.schema.json`
- `Ivan-VHS/Reaper/schemas/atomic-quantum-functions.v1.schema.json`
- `Ivan-VHS/VentuSample/schemas/atomic-quantum-functions.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/atomic-quantum-functions.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/atomic-quantum-functions.v1.schema.json`

### `test_resilience_policy.py` — 8 identical copies / 5 repositories

- Blob SHA: `caf9c63371900ff4797792e0b5de7bb9db0badae`
- Size: 2790 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_resilience_policy.py`
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_resilience_policy.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_resilience_policy.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_resilience_policy.py`
- `Ivan-VHS/Reaper/tests/test_resilience_policy.py`
- `Ivan-VHS/VentuSample/tests/test_resilience_policy.py`
- `Ivan-VHS/Pytyliki/tests/test_resilience_policy.py`
- `Ivan-VHS/OPlague/tests/test_resilience_policy.py`

### `resource-allocation.v1.schema.json` — 8 identical copies / 5 repositories

- Blob SHA: `66a576cb3fd10c1f1f59072358c8f4346ac334a5`
- Size: 2136 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/resource-allocation.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/resource-allocation.v1.schema.json`
- `Ivan-VHS/DAK/projects/reaper/schemas/resource-allocation.v1.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/resource-allocation.v1.schema.json`
- `Ivan-VHS/Reaper/schemas/resource-allocation.v1.schema.json`
- `Ivan-VHS/VentuSample/schemas/resource-allocation.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/resource-allocation.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/resource-allocation.v1.schema.json`

### `resource-allocation-500-uah.json` — 8 identical copies / 5 repositories

- Blob SHA: `3dbcb034ca3e25742940dc305b2c35a8ba9f2eae`
- Size: 543 bytes
- `Ivan-VHS/DAK/projects/oplague/examples/resource-allocation-500-uah.json`
- `Ivan-VHS/DAK/projects/pytyliki/examples/resource-allocation-500-uah.json`
- `Ivan-VHS/DAK/projects/reaper/examples/resource-allocation-500-uah.json`
- `Ivan-VHS/DAK/projects/ventusample/examples/resource-allocation-500-uah.json`
- `Ivan-VHS/Reaper/examples/resource-allocation-500-uah.json`
- `Ivan-VHS/VentuSample/examples/resource-allocation-500-uah.json`
- `Ivan-VHS/Pytyliki/examples/resource-allocation-500-uah.json`
- `Ivan-VHS/OPlague/examples/resource-allocation-500-uah.json`

### `dakstory.py` — 7 identical copies / 5 repositories

- Blob SHA: `63c89c37efb635baefd8315b94afe6a70a799965`
- Size: 23883 bytes
- `Ivan-VHS/DAK/projects/oplague/scripts/dakstory.py`
- `Ivan-VHS/DAK/projects/pytyliki/scripts/dakstory.py`
- `Ivan-VHS/DAK/projects/ventusample/scripts/dakstory.py`
- `Ivan-VHS/Reaper/scripts/dakstory.py`
- `Ivan-VHS/VentuSample/scripts/dakstory.py`
- `Ivan-VHS/Pytyliki/scripts/dakstory.py`
- `Ivan-VHS/OPlague/scripts/dakstory.py`

### `quality_commercial.py` — 7 identical copies / 4 repositories

- Blob SHA: `b48db997e427ea5a9663d24a9e2eeb8ebf1bf8ff`
- Size: 11269 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/quality_commercial.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/quality_commercial.py`
- `Ivan-VHS/DAK/projects/reaper/tools/quality_commercial.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/quality_commercial.py`
- `Ivan-VHS/VentuSample/tools/quality_commercial.py`
- `Ivan-VHS/Pytyliki/tools/quality_commercial.py`
- `Ivan-VHS/OPlague/tools/quality_commercial.py`

### `quality_remediation.py` — 7 identical copies / 4 repositories

- Blob SHA: `52beaa79247a5de78681a01b3660b062c97c68aa`
- Size: 8303 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/quality_remediation.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/quality_remediation.py`
- `Ivan-VHS/DAK/projects/reaper/tools/quality_remediation.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/quality_remediation.py`
- `Ivan-VHS/VentuSample/tools/quality_remediation.py`
- `Ivan-VHS/Pytyliki/tools/quality_remediation.py`
- `Ivan-VHS/OPlague/tools/quality_remediation.py`

### `improvement_conflict.py` — 7 identical copies / 4 repositories

- Blob SHA: `8267b5a11f1fb516e15b10ea3d3ad308e11ccc69`
- Size: 8290 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/improvement_conflict.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/improvement_conflict.py`
- `Ivan-VHS/DAK/projects/reaper/tools/improvement_conflict.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/improvement_conflict.py`
- `Ivan-VHS/VentuSample/tools/improvement_conflict.py`
- `Ivan-VHS/Pytyliki/tools/improvement_conflict.py`
- `Ivan-VHS/OPlague/tools/improvement_conflict.py`

### `validate_markdown_inventory.py` — 7 identical copies / 4 repositories

- Blob SHA: `7dc4f1ce7028a3caeaa0bbe3dc0916632ac53cb8`
- Size: 7392 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/reaper/tools/validate_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/validate_markdown_inventory.py`
- `Ivan-VHS/VentuSample/tools/validate_markdown_inventory.py`
- `Ivan-VHS/Pytyliki/tools/validate_markdown_inventory.py`
- `Ivan-VHS/OPlague/tools/validate_markdown_inventory.py`

### `report_envelope.py` — 7 identical copies / 5 repositories

- Blob SHA: `1598deef22fcc572ae2c5127ee87ccb3bb2eb704`
- Size: 6278 bytes
- `Ivan-VHS/DAK/projects/pytyliki/tools/report_envelope.py`
- `Ivan-VHS/DAK/projects/reaper/tools/report_envelope.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/report_envelope.py`
- `Ivan-VHS/Reaper/tools/report_envelope.py`
- `Ivan-VHS/VentuSample/tools/report_envelope.py`
- `Ivan-VHS/Pytyliki/tools/report_envelope.py`
- `Ivan-VHS/OPlague/tools/report_envelope.py`

### `catalog.v1.json` — 7 identical copies / 5 repositories

- Blob SHA: `3d1d17acaa9e6f3bb01db0d5b68fa5339c2a1f43`
- Size: 5068 bytes
- `Ivan-VHS/DAK/projects/oplague/federation/plugins/catalog.v1.json`
- `Ivan-VHS/DAK/projects/pytyliki/federation/plugins/catalog.v1.json`
- `Ivan-VHS/DAK/projects/ventusample/federation/plugins/catalog.v1.json`
- `Ivan-VHS/Reaper/federation/plugins/catalog.v1.json`
- `Ivan-VHS/VentuSample/federation/plugins/catalog.v1.json`
- `Ivan-VHS/Pytyliki/federation/plugins/catalog.v1.json`
- `Ivan-VHS/OPlague/federation/plugins/catalog.v1.json`

### `quality-remediation.v1.schema.json` — 7 identical copies / 4 repositories

- Blob SHA: `014da675ba7b865c13d5b80667f138dd7f7f4eda`
- Size: 5036 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/quality-remediation.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/quality-remediation.v1.schema.json`
- `Ivan-VHS/DAK/projects/reaper/schemas/quality-remediation.v1.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/quality-remediation.v1.schema.json`
- `Ivan-VHS/VentuSample/schemas/quality-remediation.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/quality-remediation.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/quality-remediation.v1.schema.json`

### `test_report_envelope.py` — 7 identical copies / 5 repositories

- Blob SHA: `8053449772640754ea2e3a620f44d6097a6cf262`
- Size: 3390 bytes
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_report_envelope.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_report_envelope.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_report_envelope.py`
- `Ivan-VHS/Reaper/tests/test_report_envelope.py`
- `Ivan-VHS/VentuSample/tests/test_report_envelope.py`
- `Ivan-VHS/Pytyliki/tests/test_report_envelope.py`
- `Ivan-VHS/OPlague/tests/test_report_envelope.py`

### `validate_plugin_federation.py` — 7 identical copies / 5 repositories

- Blob SHA: `1c76d199a4d0567e7d83f3f1cab44c17b76d98ec`
- Size: 3269 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_plugin_federation.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_plugin_federation.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/validate_plugin_federation.py`
- `Ivan-VHS/Reaper/tools/validate_plugin_federation.py`
- `Ivan-VHS/VentuSample/tools/validate_plugin_federation.py`
- `Ivan-VHS/Pytyliki/tools/validate_plugin_federation.py`
- `Ivan-VHS/OPlague/tools/validate_plugin_federation.py`

### `test_markdown_inventory.py` — 7 identical copies / 4 repositories

- Blob SHA: `dab733361b06342385267e21d20d4a3e38224553`
- Size: 3136 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_markdown_inventory.py`
- `Ivan-VHS/VentuSample/tests/test_markdown_inventory.py`
- `Ivan-VHS/Pytyliki/tests/test_markdown_inventory.py`
- `Ivan-VHS/OPlague/tests/test_markdown_inventory.py`

### `backend-engineering.v1.schema.json` — 7 identical copies / 5 repositories

- Blob SHA: `a4976373534c60841875fd0372cd3c3689e3e129`
- Size: 2814 bytes
- `Ivan-VHS/DAK/.architecture/backend-engineering.v1.schema.json`
- `Ivan-VHS/DAK/projects/oplague/.architecture/backend-engineering.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/.architecture/backend-engineering.v1.schema.json`
- `Ivan-VHS/Reaper/.architecture/backend-engineering.v1.schema.json`
- `Ivan-VHS/VentuSample/.architecture/backend-engineering.v1.schema.json`
- `Ivan-VHS/Pytyliki/.architecture/backend-engineering.v1.schema.json`
- `Ivan-VHS/OPlague/.architecture/backend-engineering.v1.schema.json`

### `ivan-vhs.plugin-catalog.v1.schema.json` — 7 identical copies / 5 repositories

- Blob SHA: `1a4e9b5c4f96fd27b6bba87840409826c14fcd48`
- Size: 1736 bytes
- `Ivan-VHS/DAK/projects/oplague/schemas/ivan-vhs.plugin-catalog.v1.schema.json`
- `Ivan-VHS/DAK/projects/pytyliki/schemas/ivan-vhs.plugin-catalog.v1.schema.json`
- `Ivan-VHS/DAK/projects/ventusample/schemas/ivan-vhs.plugin-catalog.v1.schema.json`
- `Ivan-VHS/Reaper/schemas/ivan-vhs.plugin-catalog.v1.schema.json`
- `Ivan-VHS/VentuSample/schemas/ivan-vhs.plugin-catalog.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/ivan-vhs.plugin-catalog.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/ivan-vhs.plugin-catalog.v1.schema.json`

### `REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md` — 6 identical copies / 6 repositories

- Blob SHA: `96734e8e18d7416ca37e17e660916ca2cf94616a`
- Size: 65315 bytes
- `Ivan-VHS/DAK/docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md`
- `Ivan-VHS/Reaper/docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md`
- `Ivan-VHS/VentuSample/docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md`
- `Ivan-VHS/Pytyliki/docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md`
- `Ivan-VHS/OPlague/docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md`
- `Ivan-VHS/Kaskad/docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md`

### `chatgpt-github-assistant.yml` — 6 identical copies / 6 repositories

- Blob SHA: `ed9f436da6f495123e75cfac5218baa9d8209ab8`
- Size: 17719 bytes
- `Ivan-VHS/DAK/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/Reaper/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/VentuSample/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/Pytyliki/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/OPlague/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/Kaskad/.github/workflows/chatgpt-github-assistant.yml`

### `installer.py` — 6 identical copies / 6 repositories

- Blob SHA: `3d978f6a03da4819fd1ec38bef4bd67b30ce5307`
- Size: 17403 bytes
- `Ivan-VHS/DAK/.ivhs-package-manager/installer.py`
- `Ivan-VHS/Reaper/.ivhs-package-manager/installer.py`
- `Ivan-VHS/VentuSample/.ivhs-package-manager/installer.py`
- `Ivan-VHS/Pytyliki/.ivhs-package-manager/installer.py`
- `Ivan-VHS/OPlague/.ivhs-package-manager/installer.py`
- `Ivan-VHS/Kaskad/.ivhs-package-manager/installer.py`

### `verify_ecosystem_contracts.py` — 6 identical copies / 6 repositories

- Blob SHA: `9c6256602911b8486a350011faa7dac00d59242a`
- Size: 14117 bytes
- `Ivan-VHS/DAK/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/Reaper/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/VentuSample/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/Pytyliki/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/OPlague/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/Kaskad/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`

### `validate_orchestration_contract.py` — 6 identical copies / 6 repositories

- Blob SHA: `340cb4a73dca1684c12b15d68423ef1b57e100d1`
- Size: 13976 bytes
- `Ivan-VHS/DAK/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/Reaper/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/VentuSample/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/Pytyliki/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/OPlague/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/Kaskad/.github/scripts/validate_orchestration_contract.py`

### `typography-v1.json` — 6 identical copies / 6 repositories

- Blob SHA: `9c10fbef16071fe34fa511701ea667abda28761d`
- Size: 13296 bytes
- `Ivan-VHS/DAK/design-system/typography-v1.json`
- `Ivan-VHS/Reaper/design-system/typography-v1.json`
- `Ivan-VHS/VentuSample/design-system/typography-v1.json`
- `Ivan-VHS/Pytyliki/design-system/typography-v1.json`
- `Ivan-VHS/OPlague/design-system/typography-v1.json`
- `Ivan-VHS/Kaskad/design-system/typography-v1.json`

### `ivhs_sovereign.py` — 6 identical copies / 6 repositories

- Blob SHA: `68b635cf09e044cb515ddee1ca31d55e8961aa61`
- Size: 12946 bytes
- `Ivan-VHS/DAK/tools/ivhs_sovereign.py`
- `Ivan-VHS/Reaper/tools/ivhs_sovereign.py`
- `Ivan-VHS/VentuSample/tools/ivhs_sovereign.py`
- `Ivan-VHS/Pytyliki/tools/ivhs_sovereign.py`
- `Ivan-VHS/OPlague/tools/ivhs_sovereign.py`
- `Ivan-VHS/Kaskad/tools/ivhs_sovereign.py`

### `DESIGN_REVIEW.md` — 6 identical copies / 6 repositories

- Blob SHA: `144c19922fd69d8162921aba85e866947ab7fc21`
- Size: 10736 bytes
- `Ivan-VHS/DAK/DESIGN_REVIEW.md`
- `Ivan-VHS/Reaper/DESIGN_REVIEW.md`
- `Ivan-VHS/VentuSample/DESIGN_REVIEW.md`
- `Ivan-VHS/Pytyliki/DESIGN_REVIEW.md`
- `Ivan-VHS/OPlague/DESIGN_REVIEW.md`
- `Ivan-VHS/Kaskad/DESIGN_REVIEW.md`

### `app.js` — 6 identical copies / 6 repositories

- Blob SHA: `c01627c7e5087737d7e072d1df8803beb7341dcb`
- Size: 10656 bytes
- `Ivan-VHS/DAK/control-center/app.js`
- `Ivan-VHS/Reaper/control-center/app.js`
- `Ivan-VHS/VentuSample/control-center/app.js`
- `Ivan-VHS/Pytyliki/control-center/app.js`
- `Ivan-VHS/OPlague/control-center/app.js`
- `Ivan-VHS/Kaskad/control-center/app.js`

### `validate_continuity_doctrine.mjs` — 6 identical copies / 6 repositories

- Blob SHA: `1f9f1c813539cbd5dec5b08da0e4de1026572fc9`
- Size: 9916 bytes
- `Ivan-VHS/DAK/tools/validate_continuity_doctrine.mjs`
- `Ivan-VHS/Reaper/tools/validate_continuity_doctrine.mjs`
- `Ivan-VHS/VentuSample/tools/validate_continuity_doctrine.mjs`
- `Ivan-VHS/Pytyliki/tools/validate_continuity_doctrine.mjs`
- `Ivan-VHS/OPlague/tools/validate_continuity_doctrine.mjs`
- `Ivan-VHS/Kaskad/tools/validate_continuity_doctrine.mjs`

### `validate_backend_engineering.py` — 6 identical copies / 4 repositories

- Blob SHA: `52cb811aaadef9682bb4046551a8ec56f5fc969a`
- Size: 9824 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_backend_engineering.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_backend_engineering.py`
- `Ivan-VHS/DAK/tools/validate_backend_engineering.py`
- `Ivan-VHS/Reaper/tools/validate_backend_engineering.py`
- `Ivan-VHS/VentuSample/tools/validate_backend_engineering.py`
- `Ivan-VHS/OPlague/tools/validate_backend_engineering.py`

### `creative.identity-lexicon.v1.schema.json` — 6 identical copies / 6 repositories

- Blob SHA: `71c3285dcc67c82d36fdc2cd4ba61aa4047e9086`
- Size: 9819 bytes
- `Ivan-VHS/DAK/schemas/creative.identity-lexicon.v1.schema.json`
- `Ivan-VHS/Reaper/schemas/creative.identity-lexicon.v1.schema.json`
- `Ivan-VHS/VentuSample/vocabulary/creative.identity-lexicon.v1.schema.json`
- `Ivan-VHS/Pytyliki/schemas/creative.identity-lexicon.v1.schema.json`
- `Ivan-VHS/OPlague/schemas/creative.identity-lexicon.v1.schema.json`
- `Ivan-VHS/Kaskad/schemas/creative.identity-lexicon.v1.schema.json`

## Interpretation and safe disposition

A hash match establishes byte identity only. Before consolidating a copy, classify its role as canonical source, generated projection, vendor/upstream material, compatibility shim, test fixture, or independent product-owned artifact. Inspect imports, build targets, workflow callers, licences, package boundaries and history. Migrate consumers to the canonical owner, run parity and clean-build tests, then retire the duplicate in a separately reviewed change.

**No source, schema, workflow, license, product identity file, or asset is removed by this audit.** The complete machine-readable path list is in `.architecture/cross-repository-exact-duplicates.v1.json`.
