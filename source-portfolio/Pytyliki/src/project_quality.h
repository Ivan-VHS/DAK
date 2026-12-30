#ifndef PYTYLIKI_PROJECT_QUALITY_H
#define PYTYLIKI_PROJECT_QUALITY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PYTYLIKI_PROJECT_QUALITY_ABI_VERSION 1u
#define PL_QUALITY_CONCEPT_COUNT 6u
#define PL_QUALITY_ALIASES_PER_CONCEPT 20u
#define PL_QUALITY_MAX_FORMULAS 32u

typedef enum {
    PL_QUALITY_SPECIALIZATION = 0,
    PL_QUALITY_TACTFULNESS,
    PL_QUALITY_FORMULA_TECHNICALITY,
    PL_QUALITY_NAMING,
    PL_QUALITY_MARKETING,
    PL_QUALITY_RECOGNITION
} pl_quality_dimension_v1;

typedef struct {
    const char *id;
    const char *label_en;
    const char *label_ru;
    const char *definition;
    const char *const *aliases_ru;
    size_t alias_count;
} pl_quality_concept_v1;

typedef enum {
    PL_FORMULA_BINARY32 = 0,
    PL_FORMULA_BINARY64,
    PL_FORMULA_DECIMAL128,
    PL_FORMULA_EXACT_INTEGER
} pl_formula_precision_v1;

typedef enum {
    PL_ROUND_NEAREST_EVEN = 0,
    PL_ROUND_TOWARD_ZERO,
    PL_ROUND_DOWN,
    PL_ROUND_UP
} pl_rounding_mode_v1;

typedef struct {
    const char *id;
    const char *unit;
    pl_formula_precision_v1 precision;
    pl_rounding_mode_v1 rounding;
    double absolute_tolerance;
    double relative_tolerance;
    int deterministic;
} pl_formula_contract_v1;

typedef enum {
    PL_QUALITY_AUDIENCE_END_USER = 0,
    PL_QUALITY_AUDIENCE_OPERATOR,
    PL_QUALITY_AUDIENCE_DEVELOPER
} pl_quality_audience_v1;

typedef enum {
    PL_QUALITY_TONE_RESPECTFUL = 0,
    PL_QUALITY_TONE_NEUTRAL
} pl_quality_tone_v1;

typedef enum {
    PL_QUALITY_URGENCY_INFORMATIONAL = 0,
    PL_QUALITY_URGENCY_NOTICE,
    PL_QUALITY_URGENCY_WARNING,
    PL_QUALITY_URGENCY_CRITICAL
} pl_quality_urgency_v1;

typedef enum {
    PL_RECOGNITION_UNMEASURED = 0,
    PL_RECOGNITION_MEASURED
} pl_recognition_status_v1;

typedef enum {
    PL_QUALITY_OK = 0,
    PL_QUALITY_INVALID_ARGUMENT,
    PL_QUALITY_INVALID_SPECIALIZATION,
    PL_QUALITY_INVALID_INTERACTION,
    PL_QUALITY_INVALID_FORMULA,
    PL_QUALITY_INVALID_NAME,
    PL_QUALITY_UNSUPPORTED_MARKETING_CLAIM,
    PL_QUALITY_INVALID_RECOGNITION
} pl_quality_status_v1;

typedef struct {
    const char *id;
    const char *statement;
    const char *const *evidence_refs;
    size_t evidence_count;
} pl_marketing_claim_v1;

typedef struct {
    const char *specialization_id;
    const char *const *scope_ids;
    size_t scope_count;
    const char *const *exclusion_ids;
    size_t exclusion_count;
    pl_quality_audience_v1 audience;
    pl_quality_tone_v1 tone;
    pl_quality_urgency_v1 urgency;
    int consent_required;
    int uncertainty_explicit;
    const char *brand_name;
    const char *name_slug;
    const char *value_proposition;
    const pl_marketing_claim_v1 *claims;
    size_t claim_count;
    pl_recognition_status_v1 recognition;
    size_t recognition_sample_count;
    const char *recognition_source_id;
    unsigned recognition_window_days;
    double recognition_rate;
    const pl_formula_contract_v1 *formulas;
    size_t formula_count;
} pl_project_quality_profile_v1;

size_t pl_quality_concept_count(void);
const pl_quality_concept_v1 *pl_quality_concept_at(size_t index);
const pl_quality_concept_v1 *pl_quality_concept_find(const char *id);
size_t pl_quality_alias_lookup(
    const char *alias,
    const pl_quality_concept_v1 **matches,
    size_t capacity
);
int pl_quality_concept_validate(void);

int pl_quality_slug_valid(const char *slug);
int pl_quality_slug_registry_validate(const char *const *slugs, size_t count);
pl_quality_status_v1 pl_quality_profile_validate(
    const pl_project_quality_profile_v1 *profile
);
int pl_quality_formula_matches(
    const pl_formula_contract_v1 *contract,
    double actual,
    double expected,
    double *absolute_error
);

#ifdef __cplusplus
}
#endif

#endif
