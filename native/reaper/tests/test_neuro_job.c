#include "dak/reaper/neuro_job.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static DakNeuroJobRequest valid_request(void) {
    DakNeuroJobRequest request;
    memset(&request, 0, sizeof(request));
    request.abi_version = DAK_NEURO_JOB_ABI;
    request.structure_size = (uint32_t)sizeof(request);
    (void)strcpy(request.request_id, "neurolink-test-001");
    (void)strcpy(request.model_id, "rvoid-test-model");
    memset(request.model_sha256, 0x11, sizeof(request.model_sha256));
    memset(request.input_sha256, 0x22, sizeof(request.input_sha256));
    request.job_kind = DAK_NEURO_JOB_INFER;
    request.backend_preference = DAK_NEURO_BACKEND_CPU;
    request.privacy_mode = DAK_NEURO_PRIVACY_LOCAL_ONLY;
    request.rank = 2U;
    request.dimensions[0] = 32U;
    request.dimensions[1] = 64U;
    request.batch_size = 1U;
    request.deadline_ms = 30000U;
    request.memory_budget_mib = 64U;
    request.available_capabilities =
        DAK_NEURO_CAP_COMPUTE_TENSOR | DAK_NEURO_CAP_MEMORY_REGION;
    request.flags =
        DAK_NEURO_FLAG_MODEL_BOUND |
        DAK_NEURO_FLAG_PROVENANCE_VERIFIED |
        DAK_NEURO_FLAG_RIGHTS_VERIFIED;
    return request;
}

static void test_cpu_admission(void) {
    DakNeuroJobRequest request = valid_request();
    DakNeuroJobAdmission admission;
    memset(&admission, 0, sizeof(admission));
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_OK);
    assert(admission.selected_backend == DAK_NEURO_BACKEND_SELECTED_CPU);
    assert(admission.tensor_elements == 2048U);
    assert(admission.required_capabilities ==
        (DAK_NEURO_CAP_COMPUTE_TENSOR | DAK_NEURO_CAP_MEMORY_REGION));
}

static void test_shape_and_budget_rejection(void) {
    DakNeuroJobRequest request = valid_request();
    DakNeuroJobAdmission admission;
    request.dimensions[0] = 0U;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_INVALID_SHAPE);

    request = valid_request();
    request.dimensions[0] = 4096U;
    request.dimensions[1] = 4096U;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_INVALID_SHAPE);

    request = valid_request();
    request.memory_budget_mib = 0U;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_RESOURCE_LIMIT);
}

static void test_gpu_capability_and_fallback(void) {
    DakNeuroJobRequest request = valid_request();
    DakNeuroJobAdmission admission;
    request.backend_preference = DAK_NEURO_BACKEND_GPU;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_CAPABILITY_DENIED);

    request.flags |= DAK_NEURO_FLAG_ALLOW_CPU_FALLBACK;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_OK);
    assert(admission.selected_backend == DAK_NEURO_BACKEND_SELECTED_CPU);

    request.flags &= ~DAK_NEURO_FLAG_ALLOW_CPU_FALLBACK;
    request.available_capabilities |=
        DAK_NEURO_CAP_DEVICE_ACCELERATOR | DAK_NEURO_CAP_DEVICE_DMA;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_OK);
    assert(admission.selected_backend == DAK_NEURO_BACKEND_SELECTED_GPU);
}

static void test_privacy_and_training_governance(void) {
    DakNeuroJobRequest request = valid_request();
    DakNeuroJobAdmission admission;
    request.flags |= DAK_NEURO_FLAG_EXTERNAL_TRANSFER;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_PRIVACY_DENIED);

    request = valid_request();
    request.job_kind = DAK_NEURO_JOB_TRAIN;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_TRAINING_GOVERNANCE_DENIED);

    request.flags |=
        DAK_NEURO_FLAG_CONSENT_VERIFIED |
        DAK_NEURO_FLAG_OPERATOR_APPROVED |
        DAK_NEURO_FLAG_TRAIN_TEST_SPLITS_DISTINCT |
        DAK_NEURO_FLAG_TEST_SPLIT_HELD_OUT;
    memset(request.dataset_sha256, 0x33, sizeof(request.dataset_sha256));
    memset(request.train_split_sha256, 0x44, sizeof(request.train_split_sha256));
    memset(request.validation_split_sha256, 0x55, sizeof(request.validation_split_sha256));
    memset(request.test_split_sha256, 0x66, sizeof(request.test_split_sha256));
    request.epochs = 4U;
    request.train_batch_size = 8U;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_OK);
}

static void test_abi_and_digest_rejection(void) {
    DakNeuroJobRequest request = valid_request();
    DakNeuroJobAdmission admission;
    request.abi_version = 99U;
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_UNSUPPORTED_ABI);

    request = valid_request();
    memset(request.model_sha256, 0, sizeof(request.model_sha256));
    assert(dak_neuro_job_admit(&request, &admission) == DAK_NEURO_JOB_INVALID_DIGEST);
}

int main(void) {
    test_cpu_admission();
    test_shape_and_budget_rejection();
    test_gpu_capability_and_fallback();
    test_privacy_and_training_governance();
    test_abi_and_digest_rejection();
    puts("DAK_NEURO_JOB:PASS");
    return 0;
}
