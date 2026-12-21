#ifndef DAK_PRODUCTION_READINESS_H
#define DAK_PRODUCTION_READINESS_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_READINESS_EXPECTED_ITEMS 222U
#define DAK_READINESS_MAX_ITEMS 222U
#define DAK_READINESS_MAX_EVIDENCE 444U
#define DAK_READINESS_SECTION_CAP 192U
#define DAK_READINESS_DESCRIPTION_CAP 384U
#define DAK_READINESS_COMMAND_CAP 256U
#define DAK_READINESS_ARTIFACT_CAP 256U
#define DAK_READINESS_TARGET_CAP 128U
#define DAK_READINESS_REVISION_CAP 96U

typedef enum dak_readiness_scope {
    DAK_READINESS_SCOPE_OS = 1,
    DAK_READINESS_SCOPE_APP = 2,
    DAK_READINESS_SCOPE_BOTH = 3
} dak_readiness_scope;

typedef enum dak_readiness_profile {
    DAK_READINESS_PROFILE_OS = 1,
    DAK_READINESS_PROFILE_APP = 2
} dak_readiness_profile;

typedef enum dak_readiness_status {
    DAK_READINESS_STATUS_UNKNOWN = 0,
    DAK_READINESS_STATUS_PLANNED = 1,
    DAK_READINESS_STATUS_PARTIAL = 2,
    DAK_READINESS_STATUS_VERIFIED = 3,
    DAK_READINESS_STATUS_BLOCKED = 4
} dak_readiness_status;

typedef struct dak_readiness_item {
    unsigned int id;
    unsigned int section_id;
    dak_readiness_scope scope;
    char section_title[DAK_READINESS_SECTION_CAP];
    char description[DAK_READINESS_DESCRIPTION_CAP];
} dak_readiness_item;

typedef struct dak_readiness_evidence {
    unsigned int item_id;
    dak_readiness_profile profile;
    dak_readiness_status status;
    char command[DAK_READINESS_COMMAND_CAP];
    char artifact[DAK_READINESS_ARTIFACT_CAP];
    char target[DAK_READINESS_TARGET_CAP];
    char revision[DAK_READINESS_REVISION_CAP];
} dak_readiness_evidence;

typedef struct dak_readiness_summary {
    size_t total;
    size_t unknown;
    size_t planned;
    size_t partial;
    size_t verified;
    size_t blocked;
    bool candidate_for_review;
} dak_readiness_summary;

/* Parse one tab-separated catalog or evidence record. Newline is optional. */
int dak_readiness_parse_catalog_row(const char *line,
                                    dak_readiness_item *item,
                                    char *error,
                                    size_t error_capacity);
int dak_readiness_parse_evidence_row(const char *line,
                                     dak_readiness_evidence *evidence,
                                     char *error,
                                     size_t error_capacity);

/* Validate a complete ordered catalog and its evidence ledger. */
int dak_readiness_validate_catalog(const dak_readiness_item *items,
                                   size_t item_count,
                                   size_t expected_count,
                                   char *error,
                                   size_t error_capacity);
int dak_readiness_validate_evidence(const dak_readiness_item *items,
                                    size_t item_count,
                                    const dak_readiness_evidence *evidence,
                                    size_t evidence_count,
                                    char *error,
                                    size_t error_capacity);

int dak_readiness_evaluate(const dak_readiness_item *items,
                           size_t item_count,
                           const dak_readiness_evidence *evidence,
                           size_t evidence_count,
                           dak_readiness_profile profile,
                           dak_readiness_summary *summary,
                           char *error,
                           size_t error_capacity);

const char *dak_readiness_scope_name(dak_readiness_scope scope);
const char *dak_readiness_profile_name(dak_readiness_profile profile);
const char *dak_readiness_status_name(dak_readiness_status status);

#ifdef __cplusplus
}
#endif

#endif /* DAK_PRODUCTION_READINESS_H */
