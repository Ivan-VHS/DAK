#include "ivh/function_access.h"

const fa_item fa_project_items[] = {
    {"pnp-inventory", "Windows PnP inventory", "Devices", FA_STATUS_C_NATIVE, FA_ROUTE_CLI, "oplage_devices.exe / native/device_inventory", "C11 SetupAPI and Configuration Manager read-only provider; present devices only; hard limit 4096; no driver install, load or device mutation."},
    {"inf-zip-inspection", "INF/ZIP package inspection", "Packages", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "oplage_app.py → Packages", "Read-only metadata and hashes; no extraction or execution."},
    {"authenticode", "Authenticode signature and trust verification", "Security", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "oplage_authenticode_verify_file_utf8 / WinVerifyTrust", "Verifies local file trust without UI or network retrieval; revocation status is not checked by this action."},
    {"authenticode-verify", "Verify Authenticode trust policy", "Security", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "Function Access → authenticode-verify", "Checks one local file through Windows WinTrust; non-Windows reports platform-unavailable, and revocation is not checked."},
    {"architecture-map", "Architecture mapping", "Compatibility", FA_STATUS_HOST_ONLY, FA_ROUTE_CLI, "FEATURES.md / architecture tools", "Mapping is evidence, not a driver certification."},
    {"compatibility-graph", "Exact hardware-ID compatibility graph", "Compatibility", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "OPlague compatibility tab", "Matches are candidates only."},
    {"udrv-inspection", "UDRV manifest inspection", "Packages", FA_STATUS_PARTIAL, FA_ROUTE_CLI, "UDRV v1 tools and schema", "Metadata and digest inspection only; no driver loading."},
    {"opl-readonly", "OPL read-only inspection language", "Inspection", FA_STATUS_PARTIAL, FA_ROUTE_CLI, "oplag CLI", "Bounded workspace-confined inspection; no binary loading."},
    {"batch-reports", "Batch inspection reports", "Reports", FA_STATUS_HOST_ONLY, FA_ROUTE_CLI, "tools/inspection_batch.py", "Local report generation; desktop coverage incomplete."},
    {"evidence-case", "Evidence Case v1", "Evidence", FA_STATUS_PARTIAL, FA_ROUTE_CLI, "tools/evidence_case.py", "Hash chain is not a signature or verdict."},
    {"drive-lens", "DRIVE-LENS provenance pseudonyms", "Evidence", FA_STATUS_HOST_ONLY, FA_ROUTE_CLI, "DRIVE_LENS evidence ledger", "Pseudonyms do not certify devices or people."},
    {"snapshots", "Versioned device snapshots", "Evidence", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "tools/device_registry.py", "Offline comparison; source provenance required."},
    {"metrics", "Metric profile comparison", "Analysis", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "tools/metric_analysis.py", "Supplied normalized values only."},
    {"clinical-advisory", "Clinical Systems advisory checks", "Governance", FA_STATUS_HOST_ONLY, FA_ROUTE_CLI, "Clinical Systems CSR120", "Advisory checks are not diagnosis or certification."},
    {"native-c-catalog", "C-native function access registry", "Developer tools", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "native/function_access", "C action dispatch connects read-only PnP enumeration and Windows Authenticode trust verification. Package inspection, evidence and driver operations remain separate host modules."},
};
const size_t fa_project_item_count = sizeof(fa_project_items) / sizeof(fa_project_items[0]);
