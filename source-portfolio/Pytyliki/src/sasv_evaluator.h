#ifndef PYTYLIKI_SASV_EVALUATOR_H
#define PYTYLIKI_SASV_EVALUATOR_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define PL_SASV_MAX_REQUIRED_ASSAYS 64u
#define PL_SASV_MAX_MEASUREMENTS 128u
#define PL_SASV_ASSAY_ID_MAX 40u
#define PL_SASV_UNIT_MAX 24u

typedef enum {
    PL_SASV_ORIGIN_ENVIRONMENTAL_WATER = 1,
    PL_SASV_ORIGIN_CONTROL_WATER = 2,
    PL_SASV_ORIGIN_PLANT_ASSOCIATED_WATER = 3,
    PL_SASV_ORIGIN_PLANT_EXTRACT = 4,
    PL_SASV_ORIGIN_NON_HUMAN_MATERIAL = 5
} pl_sasv_sample_origin;

typedef enum { PL_SASV_QUALITY_VALID=1, PL_SASV_QUALITY_QUALIFIED=2,
    PL_SASV_QUALITY_INVALID=3, PL_SASV_QUALITY_STALE=4,
    PL_SASV_QUALITY_BELOW_LIMIT=5, PL_SASV_QUALITY_NOT_MEASURED=6
} pl_sasv_quality;

typedef enum { PL_SASV_CALIBRATION_VALID=1, PL_SASV_CALIBRATION_NOT_APPLICABLE=2,
    PL_SASV_CALIBRATION_DUE=3, PL_SASV_CALIBRATION_EXPIRED=4,
    PL_SASV_CALIBRATION_UNKNOWN=5
} pl_sasv_calibration;

typedef enum { PL_SASV_PASS=1, PL_SASV_FAIL=2, PL_SASV_INDETERMINATE=3 } pl_sasv_verdict;

enum {
    PL_SASV_REASON_MISSING_ASSAY = 1u << 0,
    PL_SASV_REASON_DUPLICATE_ASSAY = 1u << 1,
    PL_SASV_REASON_INVALID_QUALITY = 1u << 2,
    PL_SASV_REASON_UNVERIFIED_CALIBRATION = 1u << 3,
    PL_SASV_REASON_CLOCK_SKEW = 1u << 4,
    PL_SASV_REASON_CLOCK_UNCERTAINTY = 1u << 5,
    PL_SASV_REASON_RANGE_VIOLATION = 1u << 6,
    PL_SASV_REASON_INVALID_PROFILE = 1u << 7,
    PL_SASV_REASON_UNSUPPORTED_ORIGIN = 1u << 8,
    PL_SASV_REASON_INVALID_TIMESTAMP = 1u << 9,
    PL_SASV_REASON_UNIT_MISMATCH = 1u << 10
};

typedef struct {
    char assay_id[PL_SASV_ASSAY_ID_MAX];
    char unit[PL_SASV_UNIT_MAX];
    double minimum;
    double maximum;
} pl_sasv_acceptance_rule;

typedef struct {
    char assay_id[PL_SASV_ASSAY_ID_MAX];
    char unit[PL_SASV_UNIT_MAX];
    double value;
    uint64_t observed_epoch_ms;
    double clock_uncertainty_ms;
    uint32_t quality;
    uint32_t calibration;
} pl_sasv_measurement;

typedef struct {
    pl_sasv_verdict verdict;
    uint32_t reason_mask;
    uint32_t required_count;
    uint32_t supplied_count;
    uint32_t matched_count;
    uint32_t missing_count;
    uint32_t duplicate_count;
    uint32_t out_of_range_count;
    double observed_skew_ms;
    double maximum_clock_uncertainty_ms;
    /* Always true: this evaluator qualifies a research sample only. */
    uint8_t research_sample_only;
    uint8_t clinical_authorization;
    uint8_t human_subject_authorization;
    uint8_t cryogenic_equipment_authorization;
} pl_sasv_result;

/* Bounded, deterministic assessment. Return 0 for evaluated result, -1 for invalid call. */
int pl_sasv_evaluate(
    uint32_t sample_origin,
    const pl_sasv_acceptance_rule *rules, size_t rule_count,
    const pl_sasv_measurement *measurements, size_t measurement_count,
    double maximum_allowed_skew_ms,
    pl_sasv_result *output);

#ifdef __cplusplus
}
#endif
#endif
