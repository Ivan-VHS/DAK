#include "sasv_evaluator.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static const pl_sasv_acceptance_rule rules[] = {
    {"ph","pH",6.5,8.5},
    {"conductivity","uS/cm",0.0,500.0}
};
static pl_sasv_measurement good[] = {
    {"ph","pH",7.2,100000u,1.0,PL_SASV_QUALITY_VALID,PL_SASV_CALIBRATION_VALID},
    {"conductivity","uS/cm",210.0,100100u,1.0,PL_SASV_QUALITY_VALID,PL_SASV_CALIBRATION_VALID}
};

int main(void) {
    pl_sasv_result result;
    pl_sasv_measurement values[3];
    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,good,2u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_PASS);
    assert(result.research_sample_only==1u);
    assert(result.clinical_authorization==0u);
    assert(result.human_subject_authorization==0u);
    assert(result.cryogenic_equipment_authorization==0u);

    memcpy(values,good,sizeof(good));
    values[1].unit[0]='m';
    values[1].unit[1]='S';
    values[1].unit[2]='/';
    values[1].unit[3]='c';
    values[1].unit[4]='m';
    values[1].unit[5]='\\0';
    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,values,2u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_INDETERMINATE);
    assert((result.reason_mask&PL_SASV_REASON_UNIT_MISMATCH)!=0u);

    memcpy(values,good,sizeof(good));
    values[0].value=9.0;
    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,values,2u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_FAIL);
    assert(result.out_of_range_count==1u);

    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,good,1u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_INDETERMINATE);
    assert((result.reason_mask&PL_SASV_REASON_MISSING_ASSAY)!=0u);

    memcpy(values,good,sizeof(good));
    values[1].calibration=PL_SASV_CALIBRATION_UNKNOWN;
    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,values,2u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_INDETERMINATE);
    assert((result.reason_mask&PL_SASV_REASON_UNVERIFIED_CALIBRATION)!=0u);

    memcpy(values,good,sizeof(good));
    values[1].observed_epoch_ms=102000u;
    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,values,2u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_INDETERMINATE);
    assert((result.reason_mask&PL_SASV_REASON_CLOCK_SKEW)!=0u);

    memcpy(values,good,sizeof(good));
    values[2]=good[0];
    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,values,3u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_INDETERMINATE);
    assert((result.reason_mask&PL_SASV_REASON_DUPLICATE_ASSAY)!=0u);

    assert(pl_sasv_evaluate(99u,rules,2u,good,2u,500.0,&result)==0);
    assert(result.verdict==PL_SASV_INDETERMINATE);
    assert((result.reason_mask&PL_SASV_REASON_UNSUPPORTED_ORIGIN)!=0u);

    assert(pl_sasv_evaluate(PL_SASV_ORIGIN_ENVIRONMENTAL_WATER,
        rules,2u,good,2u,NAN,&result)==0);
    assert((result.reason_mask&PL_SASV_REASON_INVALID_PROFILE)!=0u);

    return 0;
}
