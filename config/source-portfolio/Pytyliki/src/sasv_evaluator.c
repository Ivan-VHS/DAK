#include "sasv_evaluator.h"
#include <math.h>
#include <string.h>

static int valid_id(const char *value) {
    size_t i;
    if (value == NULL || value[0] == '\0') return 0;
    for (i=0u; i<PL_SASV_ASSAY_ID_MAX && value[i]!='\0'; ++i) {
        const unsigned char c=(unsigned char)value[i];
        if (!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
              (c>='0'&&c<='9')||c=='_'||c=='-'||c=='.')) return 0;
    }
    return i>0u && i<PL_SASV_ASSAY_ID_MAX && value[i]=='\0';
}

static int valid_origin(uint32_t origin) {
    return origin>=PL_SASV_ORIGIN_ENVIRONMENTAL_WATER &&
           origin<=PL_SASV_ORIGIN_NON_HUMAN_MATERIAL;
}
static int valid_unit(const char *value) {
    size_t i;
    if (value == NULL || value[0] == '\0') return 0;
    for (i=0u; i<PL_SASV_UNIT_MAX && value[i]!='\0'; ++i) {
        const unsigned char c=(unsigned char)value[i];
        if (!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
              (c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||
              c=='/'||c=='^'||c=='%')) return 0;
    }
    return i>0u && i<PL_SASV_UNIT_MAX && value[i]=='\0';
}

int pl_sasv_evaluate(
    uint32_t sample_origin,
    const pl_sasv_acceptance_rule *rules, size_t rule_count,
    const pl_sasv_measurement *measurements, size_t measurement_count,
    double maximum_allowed_skew_ms,
    pl_sasv_result *output) {
    size_t i,j;
    uint64_t earliest=UINT64_MAX, latest=0u;
    int failed=0;
    if (output==NULL) return -1;
    memset(output,0,sizeof(*output));
    output->research_sample_only=1u;
    output->clinical_authorization=0u;
    output->human_subject_authorization=0u;
    output->cryogenic_equipment_authorization=0u;
    output->verdict=PL_SASV_INDETERMINATE;

    if (!valid_origin(sample_origin)) {
        output->reason_mask|=PL_SASV_REASON_UNSUPPORTED_ORIGIN;
        return 0;
    }
    if (rules==NULL || rule_count==0u || rule_count>PL_SASV_MAX_REQUIRED_ASSAYS ||
        (measurements==NULL && measurement_count!=0u) ||
        measurement_count>PL_SASV_MAX_MEASUREMENTS ||
        !isfinite(maximum_allowed_skew_ms) || maximum_allowed_skew_ms<0.0) {
        output->reason_mask|=PL_SASV_REASON_INVALID_PROFILE;
        return 0;
    }
    output->required_count=(uint32_t)rule_count;
    output->supplied_count=(uint32_t)measurement_count;

    for (i=0u; i<rule_count; ++i) {
        if (!valid_id(rules[i].assay_id) || !valid_unit(rules[i].unit) ||
            !isfinite(rules[i].minimum) || !isfinite(rules[i].maximum) ||
            rules[i].minimum>rules[i].maximum) {
            output->reason_mask|=PL_SASV_REASON_INVALID_PROFILE;
            return 0;
        }
        for (j=0u; j<i; ++j) {
            if (strcmp(rules[i].assay_id,rules[j].assay_id)==0) {
                output->reason_mask|=PL_SASV_REASON_INVALID_PROFILE;
                return 0;
            }
        }
    }

    for (i=0u; i<rule_count; ++i) {
        size_t found=0u;
        const pl_sasv_measurement *match=NULL;
        for (j=0u; j<measurement_count; ++j) {
            if (!valid_id(measurements[j].assay_id) || !valid_unit(measurements[j].unit)) {
                output->reason_mask|=PL_SASV_REASON_INVALID_PROFILE;
                return 0;
            }
            if (strcmp(rules[i].assay_id,measurements[j].assay_id)==0) {
                found++;
                match=&measurements[j];
            }
        }
        if (found==0u) {
            output->missing_count++;
            output->reason_mask|=PL_SASV_REASON_MISSING_ASSAY;
            continue;
        }
        if (found>1u) {
            output->duplicate_count++;
            output->reason_mask|=PL_SASV_REASON_DUPLICATE_ASSAY;
            continue;
        }
        output->matched_count++;
        if (strcmp(match->unit, rules[i].unit) != 0) {
            output->reason_mask|=PL_SASV_REASON_UNIT_MISMATCH;
            continue;
        }
        if (match->quality!=PL_SASV_QUALITY_VALID &&
            match->quality!=PL_SASV_QUALITY_QUALIFIED) {
            output->reason_mask|=PL_SASV_REASON_INVALID_QUALITY;
            continue;
        }
        if (match->calibration!=PL_SASV_CALIBRATION_VALID &&
            match->calibration!=PL_SASV_CALIBRATION_NOT_APPLICABLE) {
            output->reason_mask|=PL_SASV_REASON_UNVERIFIED_CALIBRATION;
            continue;
        }
        if (match->observed_epoch_ms==0u ||
            !isfinite(match->clock_uncertainty_ms) ||
            match->clock_uncertainty_ms<0.0 || !isfinite(match->value)) {
            output->reason_mask|=PL_SASV_REASON_INVALID_TIMESTAMP;
            continue;
        }
        if (match->observed_epoch_ms<earliest) earliest=match->observed_epoch_ms;
        if (match->observed_epoch_ms>latest) latest=match->observed_epoch_ms;
        if (match->clock_uncertainty_ms>output->maximum_clock_uncertainty_ms)
            output->maximum_clock_uncertainty_ms=match->clock_uncertainty_ms;
        if (match->value<rules[i].minimum || match->value>rules[i].maximum) {
            output->out_of_range_count++;
            output->reason_mask|=PL_SASV_REASON_RANGE_VIOLATION;
            failed=1;
        }
    }

    if (earliest!=UINT64_MAX) {
        output->observed_skew_ms=(double)(latest-earliest);
        if (output->observed_skew_ms>maximum_allowed_skew_ms)
            output->reason_mask|=PL_SASV_REASON_CLOCK_SKEW;
        if (output->maximum_clock_uncertainty_ms>maximum_allowed_skew_ms)
            output->reason_mask|=PL_SASV_REASON_CLOCK_UNCERTAINTY;
    }
    if (failed) output->verdict=PL_SASV_FAIL;
    else if (output->reason_mask!=0u || output->matched_count!=rule_count)
        output->verdict=PL_SASV_INDETERMINATE;
    else output->verdict=PL_SASV_PASS;
    return 0;
}
