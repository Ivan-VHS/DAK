# Cross-repository exact duplicate audit

**Snapshot:** 2026-12-21, default branches `main`  
**Method:** complete, non-truncated recursive Git tree snapshots; Git blob SHA exact equality.

## Scope

- Repositories: 10
- Tracked files: 17,209
- Total tracked bytes: 121,104,275
- Exact duplicate groups across all ten repositories: 1,219
- Groups repeated across repository boundaries: 1,025
- File occurrences belonging to cross-repository duplicate groups: 2,937

## Classification by first path in each group

- documentation-data-assets: 410 groups
- source-code: 457 groups
- governance-and-automation: 118 groups
- shared-design-assets: 40 groups

## Priority candidates for semantic review

### `validate_system_capability_profile.py` — 9 copies across 5 repositories

- Blob SHA: `3690089ea35dcf1c7d0457eaa5a0f6665fb6e793`
- Size: 9,431 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/projects/reaper/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/validate_system_capability_profile.py`
- `Ivan-VHS/DAK/tools/validate_system_capability_profile.py`
- `Ivan-VHS/Reaper/tools/validate_system_capability_profile.py`
- `Ivan-VHS/VentuSample/tools/validate_system_capability_profile.py`
- `Ivan-VHS/Pytyliki/tools/validate_system_capability_profile.py`
- `Ivan-VHS/OPlague/tools/validate_system_capability_profile.py`

### `__main__.py` — 9 copies across 2 repositories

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

### `validate_resilience_policy.py` — 8 copies across 5 repositories

- Blob SHA: `3a146abed24f654018595f79676ec6310d269ddc`
- Size: 8,410 bytes
- `Ivan-VHS/DAK/projects/oplague/scripts/validate_resilience_policy.py`
- `Ivan-VHS/DAK/projects/pytyliki/scripts/validate_resilience_policy.py`
- `Ivan-VHS/DAK/projects/reaper/scripts/validate_resilience_policy.py`
- `Ivan-VHS/DAK/projects/ventusample/scripts/validate_resilience_policy.py`
- `Ivan-VHS/Reaper/scripts/validate_resilience_policy.py`
- `Ivan-VHS/VentuSample/scripts/validate_resilience_policy.py`
- `Ivan-VHS/Pytyliki/scripts/validate_resilience_policy.py`
- `Ivan-VHS/OPlague/scripts/validate_resilience_policy.py`

### `check_prose_quality.py` — 8 copies across 5 repositories

- Blob SHA: `aae5408f0ed930ae6895a80c7ffd941958de068f`
- Size: 4,818 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/check_prose_quality.py`
- `Ivan-VHS/DAK/projects/reaper/tools/check_prose_quality.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/check_prose_quality.py`
- `Ivan-VHS/DAK/tools/check_prose_quality.py`
- `Ivan-VHS/Reaper/tools/check_prose_quality.py`
- `Ivan-VHS/VentuSample/tools/check_prose_quality.py`
- `Ivan-VHS/Pytyliki/tools/check_prose_quality.py`
- `Ivan-VHS/OPlague/tools/check_prose_quality.py`

### `test_quality_remediation.py` — 8 copies across 5 repositories

- Blob SHA: `f0c856098799d6a315259199b35b7acc68029ec9`
- Size: 3,272 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_quality_remediation.py`
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_quality_remediation.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_quality_remediation.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_quality_remediation.py`
- `Ivan-VHS/Reaper/tests/test_quality_remediation.py`
- `Ivan-VHS/VentuSample/tests/test_quality_remediation.py`
- `Ivan-VHS/Pytyliki/tests/test_quality_remediation.py`
- `Ivan-VHS/OPlague/tests/test_quality_remediation.py`

### `test_resilience_policy.py` — 8 copies across 5 repositories

- Blob SHA: `caf9c63371900ff4797792e0b5de7bb9db0badae`
- Size: 2,790 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_resilience_policy.py`
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_resilience_policy.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_resilience_policy.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_resilience_policy.py`
- `Ivan-VHS/Reaper/tests/test_resilience_policy.py`
- `Ivan-VHS/VentuSample/tests/test_resilience_policy.py`
- `Ivan-VHS/Pytyliki/tests/test_resilience_policy.py`
- `Ivan-VHS/OPlague/tests/test_resilience_policy.py`

### `dakstory.py` — 7 copies across 5 repositories

- Blob SHA: `63c89c37efb635baefd8315b94afe6a70a799965`
- Size: 23,883 bytes
- `Ivan-VHS/DAK/projects/oplague/scripts/dakstory.py`
- `Ivan-VHS/DAK/projects/pytyliki/scripts/dakstory.py`
- `Ivan-VHS/DAK/projects/ventusample/scripts/dakstory.py`
- `Ivan-VHS/Reaper/scripts/dakstory.py`
- `Ivan-VHS/VentuSample/scripts/dakstory.py`
- `Ivan-VHS/Pytyliki/scripts/dakstory.py`
- `Ivan-VHS/OPlague/scripts/dakstory.py`

### `quality_commercial.py` — 7 copies across 4 repositories

- Blob SHA: `b48db997e427ea5a9663d24a9e2eeb8ebf1bf8ff`
- Size: 11,269 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/quality_commercial.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/quality_commercial.py`
- `Ivan-VHS/DAK/projects/reaper/tools/quality_commercial.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/quality_commercial.py`
- `Ivan-VHS/VentuSample/tools/quality_commercial.py`
- `Ivan-VHS/Pytyliki/tools/quality_commercial.py`
- `Ivan-VHS/OPlague/tools/quality_commercial.py`

### `quality_remediation.py` — 7 copies across 4 repositories

- Blob SHA: `52beaa79247a5de78681a01b3660b062c97c68aa`
- Size: 8,303 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/quality_remediation.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/quality_remediation.py`
- `Ivan-VHS/DAK/projects/reaper/tools/quality_remediation.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/quality_remediation.py`
- `Ivan-VHS/VentuSample/tools/quality_remediation.py`
- `Ivan-VHS/Pytyliki/tools/quality_remediation.py`
- `Ivan-VHS/OPlague/tools/quality_remediation.py`

### `improvement_conflict.py` — 7 copies across 4 repositories

- Blob SHA: `8267b5a11f1fb516e15b10ea3d3ad308e11ccc69`
- Size: 8,290 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/improvement_conflict.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/improvement_conflict.py`
- `Ivan-VHS/DAK/projects/reaper/tools/improvement_conflict.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/improvement_conflict.py`
- `Ivan-VHS/VentuSample/tools/improvement_conflict.py`
- `Ivan-VHS/Pytyliki/tools/improvement_conflict.py`
- `Ivan-VHS/OPlague/tools/improvement_conflict.py`

### `validate_markdown_inventory.py` — 7 copies across 4 repositories

- Blob SHA: `7dc4f1ce7028a3caeaa0bbe3dc0916632ac53cb8`
- Size: 7,392 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/reaper/tools/validate_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/validate_markdown_inventory.py`
- `Ivan-VHS/VentuSample/tools/validate_markdown_inventory.py`
- `Ivan-VHS/Pytyliki/tools/validate_markdown_inventory.py`
- `Ivan-VHS/OPlague/tools/validate_markdown_inventory.py`

### `report_envelope.py` — 7 copies across 5 repositories

- Blob SHA: `1598deef22fcc572ae2c5127ee87ccb3bb2eb704`
- Size: 6,278 bytes
- `Ivan-VHS/DAK/projects/pytyliki/tools/report_envelope.py`
- `Ivan-VHS/DAK/projects/reaper/tools/report_envelope.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/report_envelope.py`
- `Ivan-VHS/Reaper/tools/report_envelope.py`
- `Ivan-VHS/VentuSample/tools/report_envelope.py`
- `Ivan-VHS/Pytyliki/tools/report_envelope.py`
- `Ivan-VHS/OPlague/tools/report_envelope.py`

### `test_report_envelope.py` — 7 copies across 5 repositories

- Blob SHA: `8053449772640754ea2e3a620f44d6097a6cf262`
- Size: 3,390 bytes
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_report_envelope.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_report_envelope.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_report_envelope.py`
- `Ivan-VHS/Reaper/tests/test_report_envelope.py`
- `Ivan-VHS/VentuSample/tests/test_report_envelope.py`
- `Ivan-VHS/Pytyliki/tests/test_report_envelope.py`
- `Ivan-VHS/OPlague/tests/test_report_envelope.py`

### `validate_plugin_federation.py` — 7 copies across 5 repositories

- Blob SHA: `1c76d199a4d0567e7d83f3f1cab44c17b76d98ec`
- Size: 3,269 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_plugin_federation.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_plugin_federation.py`
- `Ivan-VHS/DAK/projects/ventusample/tools/validate_plugin_federation.py`
- `Ivan-VHS/Reaper/tools/validate_plugin_federation.py`
- `Ivan-VHS/VentuSample/tools/validate_plugin_federation.py`
- `Ivan-VHS/Pytyliki/tools/validate_plugin_federation.py`
- `Ivan-VHS/OPlague/tools/validate_plugin_federation.py`

### `test_markdown_inventory.py` — 7 copies across 4 repositories

- Blob SHA: `dab733361b06342385267e21d20d4a3e38224553`
- Size: 3,136 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_markdown_inventory.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_markdown_inventory.py`
- `Ivan-VHS/VentuSample/tests/test_markdown_inventory.py`
- `Ivan-VHS/Pytyliki/tests/test_markdown_inventory.py`
- `Ivan-VHS/OPlague/tests/test_markdown_inventory.py`

### `chatgpt-github-assistant.yml` — 6 copies across 6 repositories

- Blob SHA: `ed9f436da6f495123e75cfac5218baa9d8209ab8`
- Size: 17,719 bytes
- `Ivan-VHS/DAK/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/Reaper/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/VentuSample/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/Pytyliki/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/OPlague/.github/workflows/chatgpt-github-assistant.yml`
- `Ivan-VHS/Kaskad/.github/workflows/chatgpt-github-assistant.yml`

### `installer.py` — 6 copies across 6 repositories

- Blob SHA: `3d978f6a03da4819fd1ec38bef4bd67b30ce5307`
- Size: 17,403 bytes
- `Ivan-VHS/DAK/.ivhs-package-manager/installer.py`
- `Ivan-VHS/Reaper/.ivhs-package-manager/installer.py`
- `Ivan-VHS/VentuSample/.ivhs-package-manager/installer.py`
- `Ivan-VHS/Pytyliki/.ivhs-package-manager/installer.py`
- `Ivan-VHS/OPlague/.ivhs-package-manager/installer.py`
- `Ivan-VHS/Kaskad/.ivhs-package-manager/installer.py`

### `verify_ecosystem_contracts.py` — 6 copies across 6 repositories

- Blob SHA: `9c6256602911b8486a350011faa7dac00d59242a`
- Size: 14,117 bytes
- `Ivan-VHS/DAK/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/Reaper/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/VentuSample/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/Pytyliki/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/OPlague/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`
- `Ivan-VHS/Kaskad/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.py`

### `validate_orchestration_contract.py` — 6 copies across 6 repositories

- Blob SHA: `340cb4a73dca1684c12b15d68423ef1b57e100d1`
- Size: 13,976 bytes
- `Ivan-VHS/DAK/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/Reaper/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/VentuSample/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/Pytyliki/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/OPlague/.github/scripts/validate_orchestration_contract.py`
- `Ivan-VHS/Kaskad/.github/scripts/validate_orchestration_contract.py`

### `ivhs_sovereign.py` — 6 copies across 6 repositories

- Blob SHA: `68b635cf09e044cb515ddee1ca31d55e8961aa61`
- Size: 12,946 bytes
- `Ivan-VHS/DAK/tools/ivhs_sovereign.py`
- `Ivan-VHS/Reaper/tools/ivhs_sovereign.py`
- `Ivan-VHS/VentuSample/tools/ivhs_sovereign.py`
- `Ivan-VHS/Pytyliki/tools/ivhs_sovereign.py`
- `Ivan-VHS/OPlague/tools/ivhs_sovereign.py`
- `Ivan-VHS/Kaskad/tools/ivhs_sovereign.py`

### `app.js` — 6 copies across 6 repositories

- Blob SHA: `c01627c7e5087737d7e072d1df8803beb7341dcb`
- Size: 10,656 bytes
- `Ivan-VHS/DAK/control-center/app.js`
- `Ivan-VHS/Reaper/control-center/app.js`
- `Ivan-VHS/VentuSample/control-center/app.js`
- `Ivan-VHS/Pytyliki/control-center/app.js`
- `Ivan-VHS/OPlague/control-center/app.js`
- `Ivan-VHS/Kaskad/control-center/app.js`

### `validate_backend_engineering.py` — 6 copies across 4 repositories

- Blob SHA: `52cb811aaadef9682bb4046551a8ec56f5fc969a`
- Size: 9,824 bytes
- `Ivan-VHS/DAK/projects/oplague/tools/validate_backend_engineering.py`
- `Ivan-VHS/DAK/projects/pytyliki/tools/validate_backend_engineering.py`
- `Ivan-VHS/DAK/tools/validate_backend_engineering.py`
- `Ivan-VHS/Reaper/tools/validate_backend_engineering.py`
- `Ivan-VHS/VentuSample/tools/validate_backend_engineering.py`
- `Ivan-VHS/OPlague/tools/validate_backend_engineering.py`

### `repository_knowledge.py` — 6 copies across 6 repositories

- Blob SHA: `a9746c90f3495800dfe3efdfd3ed1f7f4e5a441b`
- Size: 9,483 bytes
- `Ivan-VHS/DAK/tools/repository_knowledge.py`
- `Ivan-VHS/Reaper/tools/repository_knowledge.py`
- `Ivan-VHS/VentuSample/tools/repository_knowledge.py`
- `Ivan-VHS/Pytyliki/tools/repository_knowledge.py`
- `Ivan-VHS/OPlague/tools/repository_knowledge.py`
- `Ivan-VHS/Kaskad/tools/repository_knowledge.py`

### `validate_palette.py` — 6 copies across 6 repositories

- Blob SHA: `f342f6a2bfff498e398879179d75bd2e58fa305a`
- Size: 6,454 bytes
- `Ivan-VHS/DAK/design-system/validate_palette.py`
- `Ivan-VHS/Reaper/design-system/validate_palette.py`
- `Ivan-VHS/VentuSample/design-system/validate_palette.py`
- `Ivan-VHS/Pytyliki/design-system/validate_palette.py`
- `Ivan-VHS/OPlague/design-system/validate_palette.py`
- `Ivan-VHS/Kaskad/design-system/validate_palette.py`

### `verify_repository_completeness.py` — 6 copies across 6 repositories

- Blob SHA: `5f68e7f9a0dc9158dea676915c61b61da9d668b8`
- Size: 6,454 bytes
- `Ivan-VHS/DAK/tools/verify_repository_completeness.py`
- `Ivan-VHS/Reaper/tools/verify_repository_completeness.py`
- `Ivan-VHS/VentuSample/tools/verify_repository_completeness.py`
- `Ivan-VHS/Pytyliki/tools/verify_repository_completeness.py`
- `Ivan-VHS/OPlague/tools/verify_repository_completeness.py`
- `Ivan-VHS/Kaskad/tools/verify_repository_completeness.py`

### `ivhs_release.py` — 6 copies across 6 repositories

- Blob SHA: `7987161121b77b9942a71735e52a5ef3734baa83`
- Size: 6,125 bytes
- `Ivan-VHS/DAK/scripts/ivhs_release.py`
- `Ivan-VHS/Reaper/scripts/ivhs_release.py`
- `Ivan-VHS/VentuSample/scripts/ivhs_release.py`
- `Ivan-VHS/Pytyliki/scripts/ivhs_release.py`
- `Ivan-VHS/OPlague/scripts/ivhs_release.py`
- `Ivan-VHS/Kaskad/scripts/ivhs_release.py`

### `registry.c` — 6 copies across 6 repositories

- Blob SHA: `88a374e3ccdcbc3c8c7ea475ffebf3af6583de8d`
- Size: 5,801 bytes
- `Ivan-VHS/DAK/native/function_access/src/registry.c`
- `Ivan-VHS/Reaper/native/function_access/src/registry.c`
- `Ivan-VHS/VentuSample/native/function_access/src/registry.c`
- `Ivan-VHS/Pytyliki/native/function_access/src/registry.c`
- `Ivan-VHS/OPlague/native/function_access/src/registry.c`
- `Ivan-VHS/Kaskad/native/function_access/src/registry.c`

### `fast-feedback.yml` — 6 copies across 6 repositories

- Blob SHA: `c0e909fe30fa76c7498f0d27b1b7af831339a81b`
- Size: 5,428 bytes
- `Ivan-VHS/DAK/.github/workflows/fast-feedback.yml`
- `Ivan-VHS/Reaper/.github/workflows/fast-feedback.yml`
- `Ivan-VHS/VentuSample/.github/workflows/fast-feedback.yml`
- `Ivan-VHS/Pytyliki/.github/workflows/fast-feedback.yml`
- `Ivan-VHS/OPlague/.github/workflows/fast-feedback.yml`
- `Ivan-VHS/Kaskad/.github/workflows/fast-feedback.yml`

### `check_readme_links.py` — 6 copies across 3 repositories

- Blob SHA: `291a153fc97560e41fe91963c82e7b243bbe4aa9`
- Size: 5,165 bytes
- `Ivan-VHS/DAK/projects/oplague/.github/scripts/check_readme_links.py`
- `Ivan-VHS/DAK/projects/pytyliki/.github/scripts/check_readme_links.py`
- `Ivan-VHS/DAK/projects/reaper/.github/scripts/check_readme_links.py`
- `Ivan-VHS/DAK/projects/ventusample/.github/scripts/check_readme_links.py`
- `Ivan-VHS/VentuSample/.github/scripts/check_readme_links.py`
- `Ivan-VHS/Pytyliki/.github/scripts/check_readme_links.py`

### `validate_language_harness.py` — 6 copies across 6 repositories

- Blob SHA: `5767fda7d0ef0fe2400d84f4e7a3d8e083ea784a`
- Size: 5,027 bytes
- `Ivan-VHS/DAK/.github/scripts/validate_language_harness.py`
- `Ivan-VHS/Reaper/.github/scripts/validate_language_harness.py`
- `Ivan-VHS/VentuSample/.github/scripts/validate_language_harness.py`
- `Ivan-VHS/Pytyliki/.github/scripts/validate_language_harness.py`
- `Ivan-VHS/OPlague/.github/scripts/validate_language_harness.py`
- `Ivan-VHS/Kaskad/.github/scripts/validate_language_harness.py`

### `test_engineering_evolution.py` — 6 copies across 4 repositories

- Blob SHA: `1ae16671b183db84cf6ba072604978f35341c60c`
- Size: 4,882 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_engineering_evolution.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_engineering_evolution.py`
- `Ivan-VHS/DAK/tests/test_engineering_evolution.py`
- `Ivan-VHS/Reaper/tests/test_engineering_evolution.py`
- `Ivan-VHS/VentuSample/tests/test_engineering_evolution.py`
- `Ivan-VHS/OPlague/tests/test_engineering_evolution.py`

### `delete-merged-branch.yml` — 6 copies across 6 repositories

- Blob SHA: `1bbcda41a105cd2589282d76fd81307108f8eb16`
- Size: 4,558 bytes
- `Ivan-VHS/DAK/.github/workflows/delete-merged-branch.yml`
- `Ivan-VHS/Reaper/.github/workflows/delete-merged-branch.yml`
- `Ivan-VHS/VentuSample/.github/workflows/delete-merged-branch.yml`
- `Ivan-VHS/Pytyliki/.github/workflows/delete-merged-branch.yml`
- `Ivan-VHS/OPlague/.github/workflows/delete-merged-branch.yml`
- `Ivan-VHS/Kaskad/.github/workflows/delete-merged-branch.yml`

### `design_review_gate.py` — 6 copies across 6 repositories

- Blob SHA: `9a38b179b1bc3d28c274af672f65acec06ac847d`
- Size: 4,485 bytes
- `Ivan-VHS/DAK/.github/scripts/design_review_gate.py`
- `Ivan-VHS/Reaper/.github/scripts/design_review_gate.py`
- `Ivan-VHS/VentuSample/.github/scripts/design_review_gate.py`
- `Ivan-VHS/Pytyliki/.github/scripts/design_review_gate.py`
- `Ivan-VHS/OPlague/.github/scripts/design_review_gate.py`
- `Ivan-VHS/Kaskad/.github/scripts/design_review_gate.py`

### `native-application-2026.yml` — 6 copies across 6 repositories

- Blob SHA: `0ca136e76fe09e59f9cd4d5739e4a3071b6edc6a`
- Size: 4,358 bytes
- `Ivan-VHS/DAK/.github/workflows/native-application-2026.yml`
- `Ivan-VHS/Reaper/.github/workflows/native-application-2026.yml`
- `Ivan-VHS/VentuSample/.github/workflows/native-application-2026.yml`
- `Ivan-VHS/Pytyliki/.github/workflows/native-application-2026.yml`
- `Ivan-VHS/OPlague/.github/workflows/native-application-2026.yml`
- `Ivan-VHS/Kaskad/.github/workflows/native-application-2026.yml`

### `runtime_v1.py` — 6 copies across 6 repositories

- Blob SHA: `184ed531d2be47dc6d769657158d009adb5a7b62`
- Size: 3,855 bytes
- `Ivan-VHS/DAK/mobile/backend/runtime_v1.py`
- `Ivan-VHS/Reaper/mobile/backend/runtime_v1.py`
- `Ivan-VHS/VentuSample/mobile/backend/runtime_v1.py`
- `Ivan-VHS/Pytyliki/mobile/backend/runtime_v1.py`
- `Ivan-VHS/OPlague/mobile/backend/runtime_v1.py`
- `Ivan-VHS/Kaskad/mobile/backend/runtime_v1.py`

### `chatgpt-command-gateway.yml` — 6 copies across 6 repositories

- Blob SHA: `1273b369a479f740b5dbb685ad57a0284c9962b5`
- Size: 3,831 bytes
- `Ivan-VHS/DAK/.github/workflows/chatgpt-command-gateway.yml`
- `Ivan-VHS/Reaper/.github/workflows/chatgpt-command-gateway.yml`
- `Ivan-VHS/VentuSample/.github/workflows/chatgpt-command-gateway.yml`
- `Ivan-VHS/Pytyliki/.github/workflows/chatgpt-command-gateway.yml`
- `Ivan-VHS/OPlague/.github/workflows/chatgpt-command-gateway.yml`
- `Ivan-VHS/Kaskad/.github/workflows/chatgpt-command-gateway.yml`

### `test_improvement_conflict.py` — 6 copies across 4 repositories

- Blob SHA: `4114c0e27d54de2941b915388b658ee63d2e1cad`
- Size: 3,261 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_improvement_conflict.py`
- `Ivan-VHS/DAK/projects/reaper/tests/test_improvement_conflict.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_improvement_conflict.py`
- `Ivan-VHS/Reaper/tests/test_improvement_conflict.py`
- `Ivan-VHS/VentuSample/tests/test_improvement_conflict.py`
- `Ivan-VHS/OPlague/tests/test_improvement_conflict.py`

### `test_ecosystem_contracts.py` — 6 copies across 6 repositories

- Blob SHA: `5101059fc50c00e4fd8ed50181a13c47955e9a53`
- Size: 3,216 bytes
- `Ivan-VHS/DAK/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.py`
- `Ivan-VHS/Reaper/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.py`
- `Ivan-VHS/VentuSample/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.py`
- `Ivan-VHS/Pytyliki/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.py`
- `Ivan-VHS/OPlague/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.py`
- `Ivan-VHS/Kaskad/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.py`

### `test_automation_roadmap.py` — 6 copies across 4 repositories

- Blob SHA: `9784e09cb322b5c2f4d7817659dd7f0128abe88a`
- Size: 2,862 bytes
- `Ivan-VHS/DAK/projects/oplague/tests/test_automation_roadmap.py`
- `Ivan-VHS/DAK/projects/pytyliki/tests/test_automation_roadmap.py`
- `Ivan-VHS/DAK/projects/ventusample/tests/test_automation_roadmap.py`
- `Ivan-VHS/VentuSample/tests/test_automation_roadmap.py`
- `Ivan-VHS/Pytyliki/tests/test_automation_roadmap.py`
- `Ivan-VHS/OPlague/tests/test_automation_roadmap.py`

### `typography-v1.h` — 6 copies across 6 repositories

- Blob SHA: `ca39a3d7be470b295a65ec093e594d6c353d785c`
- Size: 2,562 bytes
- `Ivan-VHS/DAK/design-system/typography-v1.h`
- `Ivan-VHS/Reaper/design-system/typography-v1.h`
- `Ivan-VHS/VentuSample/design-system/typography-v1.h`
- `Ivan-VHS/Pytyliki/design-system/typography-v1.h`
- `Ivan-VHS/OPlague/design-system/typography-v1.h`
- `Ivan-VHS/Kaskad/design-system/typography-v1.h`

## Interpretation

A matching Git blob SHA proves byte-for-byte identity at this snapshot. It does **not** prove interchangeable ownership, equivalent deployment role, lack of references, or safe deletion. Classify each occurrence as canonical source, generated projection, vendored/upstream content, test fixture, compatibility adapter, or independent product-owned copy. Verify imports, build targets, workflow references, data contracts, licenses and history before migrating consumers.

No code, schemas, build files, tests, licenses, assets or documentation are removed by this report. Every proposed consolidation must first move consumers to the declared canonical owner, prove compatibility with focused tests, and only then retire legacy copies in a reviewed change.
