#include "ivh/function_access.h"

const fa_item fa_project_items[] = {
    {"k3-canonical-core", "K3 canonical syntax and semantics", "Mathematics", FA_STATUS_PLANNED, FA_ROUTE_NONE, "No native C execution route", "The research corpus remains canonical; implementation in C has not shipped."},
    {"k3-omega", "K3-Ω formal extension", "Mathematics", FA_STATUS_PLANNED, FA_ROUTE_DOCUMENTATION, "docs/VYUNENKO_OMEGA_FORMAL_SYSTEM.md", "Open research obligations are not completed C functionality."},
    {"claim-registry", "Theory/theorem claim registry", "Research", FA_STATUS_HOST_ONLY, FA_ROUTE_DOCUMENTATION, "ECOSYSTEM_THEORY_CLAIMS.v1.json", "Claim status is separate from software test status."},
    {"computational-evidence", "Computational evidence", "Research", FA_STATUS_HOST_ONLY, FA_ROUTE_DOCUMENTATION, "docs/08-computational-evidence", "A computational check is not a formal proof."},
    {"source-inventory", "Repository source inventory", "Research", FA_STATUS_HOST_ONLY, FA_ROUTE_DOCUMENTATION, "ECOSYSTEM_REPOSITORY_SOURCE_INVENTORY.v1.json", "The inventory describes a captured revision."},
    {"document-search", "Offline single-file search", "Navigation", FA_STATUS_PARTIAL, FA_ROUTE_C_API, "native/research_search · kaskad_search_file", "C search reads one explicitly selected file at a time. Full corpus indexing, cross-document search and theorem/evidence graph navigation remain unported."},
    {"function-access-c", "Native C function registry", "Developer tools", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "native/function_access", "C11 catalogue and single-file search action are connected; mathematical semantics and proof engines are not ported."},
};
const size_t fa_project_item_count = sizeof(fa_project_items) / sizeof(fa_project_items[0]);
