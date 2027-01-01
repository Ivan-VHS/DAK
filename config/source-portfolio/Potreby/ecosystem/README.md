# Peer source catalogue

This directory's machine-readable full snapshots are designed to preserve the source audit manifests and quality profiles of the eight accessible peer repositories. The complete records remain authoritative in their source repositories and review branches.

| Repository | Product audit (review branch) | Quality profile (main) | Product module records | Quality-profile module records |
|---|---|---|---:|---:|
| Pytyliki | https://github.com/Ivan-VHS/Pytyliki/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/Pytyliki/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 13 | 8 |
| Reaper | https://github.com/Ivan-VHS/Reaper/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/Reaper/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 14 | 9 |
| OPlague | https://github.com/Ivan-VHS/OPlague/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/OPlague/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 12 | 8 |
| VentuSample | https://github.com/Ivan-VHS/VentuSample/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/VentuSample/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 13 | 9 |
| DAK | https://github.com/Ivan-VHS/DAK/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/DAK/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 14 | 11 |
| Kaskad | https://github.com/Ivan-VHS/Kaskad/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/Kaskad/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 12 | 8 |
| SAM | https://github.com/Ivan-VHS/SAM/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/SAM/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 13 | 8 |
| Kungen | https://github.com/Ivan-VHS/Kungen/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json | https://github.com/Ivan-VHS/Kungen/blob/main/MODULE_WEIGHT_PROFILE.v1.json | 13 | 9 |

Counts: 8 peers; 104 selected product-module records; 70 quality-profile module records. Product audits were gathered from the unmerged feat/product-core-audit-v1 review branches. Their recorded status is a source snapshot, not live qualification or an assertion that those PRs have merged. The weight profiles are on each peer's main branch.

The local patch documents the calibrated ownership boundaries and release gates. It does not vendor or execute peer repository source code inside Potreby.
