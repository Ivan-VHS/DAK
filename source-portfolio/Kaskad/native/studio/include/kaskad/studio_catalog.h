#ifndef KASKAD_STUDIO_CATALOG_H
#define KASKAD_STUDIO_CATALOG_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ks_section_id {
    KS_SECTION_HOME = 0,
    KS_SECTION_PROJECT,
    KS_SECTION_FOUNDATIONS,
    KS_SECTION_THEORY,
    KS_SECTION_ALGEBRA,
    KS_SECTION_CROSSWALKS,
    KS_SECTION_PROOFS,
    KS_SECTION_OPEN_PROBLEMS,
    KS_SECTION_COUNTEREXAMPLES,
    KS_SECTION_APPLIED_MODELS,
    KS_SECTION_EVIDENCE,
    KS_SECTION_RESEARCH,
    KS_SECTION_SCHEMAS,
    KS_SECTION_TESTS,
    KS_SECTION_NATIVE,
    KS_SECTION_INTEGRATIONS,
    KS_SECTION_WORKFLOWS,
    KS_SECTION_PEERS,
    KS_SECTION_COUNT
} ks_section_id;

typedef struct ks_section {
    ks_section_id id;
    const char *label;
    const char *relative_path;
    const char *description;
} ks_section;

const ks_section *ks_studio_sections(size_t *count);
const ks_section *ks_studio_section_find(ks_section_id id);
int ks_studio_catalog_validate(void);
int ks_studio_relative_path_valid(const char *path);
int ks_studio_is_source_extension(const char *path);

#ifdef __cplusplus
}
#endif

#endif
