#include "dak/reaper/neurolink_host.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void fill_digest(uint8_t digest[32], uint8_t value) {
    memset(digest, (int)value, 32U);
}

static DakNeuroJobRequest make_admission(size_t aggregate_elements) {
    DakNeuroJobRequest request;
    memset(&request, 0, sizeof(request));
    request.abi_version = DAK_NEURO_JOB_ABI;
    request.structure_size = (uint32_t)sizeof(request);
    (void)strcpy(request.request_id, "neurolink-host-test-001");
    (void)strcpy(request.model_id, "dak.cpu.tensor-primitives.v1");
    fill_digest(request.model_sha256, 0x11U);
    fill_digest(request.input_sha256, 0x22U);
    request.job_kind = (uint32_t)DAK_NEURO_JOB_INFER;
    request.backend_preference = (uint32_t)DAK_NEURO_BACKEND_AUTO;
    request.privacy_mode = (uint32_t)DAK_NEURO_PRIVACY_LOCAL_ONLY;
    request.rank = 1U;
    request.dimensions[0] = (uint32_t)aggregate_elements;
    request.batch_size = 1U;
    request.deadline_ms = 30000U;
    request.memory_budget_mib = 16U;
    request.available_capabilities =
        DAK_NEURO_CAP_COMPUTE_TENSOR | DAK_NEURO_CAP_MEMORY_REGION;
    request.flags =
        DAK_NEURO_FLAG_MODEL_BOUND |
        DAK_NEURO_FLAG_PROVENANCE_VERIFIED |
        DAK_NEURO_FLAG_RIGHTS_VERIFIED;
    return request;
}

static void test_matmul_execution(void) {
    const float left[] = {1.0F, 2.0F, 3.0F, 4.0F};
    const float right[] = {5.0F, 6.0F};
    float output[2] = {0.0F, 0.0F};
    DakNeuroLinkTensorCall call;
    DakNeuroLinkExecutionReport report;
    memset(&call, 0, sizeof(call));

    call.abi_version = DAK_NEUROLINK_HOST_ABI;
    call.structure_size = (uint32_t)sizeof(call);
    call.admission = make_admission(8U);
    call.operation = (uint32_t)DAK_NEUROLINK_OP_MATMUL_F32;
    call.input_a = left;
    call.a_rows = 2U;
    call.a_columns = 2U;
    call.a_capacity = 4U;
    call.input_b = right;
    call.b_rows = 2U;
    call.b_columns = 1U;
    call.b_capacity = 2U;
    call.output = output;
    call.output_rows = 2U;
    call.output_columns = 1U;
    call.output_capacity = 2U;

    assert(dak_neurolink_execute_tensor(&call, &report) == DAK_NEUROLINK_HOST_OK);
    assert(report.tensor_status == (uint32_t)DAK_NEURO_OK);
    assert(report.selected_backend == (uint32_t)DAK_NEURO_BACKEND_SELECTED_CPU);
    assert(output[0] == 17.0F);
    assert(output[1] == 39.0F);
}

static void test_attention_execution(void) {
    const float query[] = {1.0F, 0.0F};
    const float keys[] = {1.0F, 0.0F, 0.0F, 1.0F};
    const float values[] = {2.0F, 4.0F, 8.0F, 10.0F};
    float output[2] = {0.0F, 0.0F};
    DakNeuroLinkTensorCall call;
    DakNeuroLinkExecutionReport report;
    memset(&call, 0, sizeof(call));

    call.abi_version = DAK_NEUROLINK_HOST_ABI;
    call.structure_size = (uint32_t)sizeof(call);
    call.admission = make_admission(9U);
    call.operation = (uint32_t)DAK_NEUROLINK_OP_ATTENTION_F32;
    call.input_a = query;
    call.a_rows = 1U;
    call.a_columns = 2U;
    call.a_capacity = 2U;
    call.input_b = keys;
    call.b_rows = 2U;
    call.b_columns = 2U;
    call.b_capacity = 4U;
    call.input_c = values;
    call.c_rows = 2U;
    call.c_columns = 2U;
    call.c_capacity = 4U;
    call.output = output;
    call.output_rows = 1U;
    call.output_columns = 2U;
    call.output_capacity = 2U;

    assert(dak_neurolink_execute_tensor(&call, &report) == DAK_NEUROLINK_HOST_OK);
    assert(report.tensor_status == (uint32_t)DAK_NEURO_OK);
    assert(output[0] > 2.0F && output[0] < 8.0F);
    assert(output[1] > 4.0F && output[1] < 10.0F);
}

static void test_policy_and_shape_denials(void) {
    const float left[] = {1.0F, 2.0F, 3.0F, 4.0F};
    const float right[] = {5.0F, 6.0F};
    float output[2] = {0.0F, 0.0F};
    DakNeuroLinkTensorCall call;
    DakNeuroLinkExecutionReport report;
    memset(&call, 0, sizeof(call));

    call.abi_version = DAK_NEUROLINK_HOST_ABI;
    call.structure_size = (uint32_t)sizeof(call);
    call.admission = make_admission(4U);
    call.operation = (uint32_t)DAK_NEUROLINK_OP_MATMUL_F32;
    call.input_a = left;
    call.a_rows = 2U;
    call.a_columns = 2U;
    call.a_capacity = 4U;
    call.input_b = right;
    call.b_rows = 2U;
    call.b_columns = 1U;
    call.b_capacity = 2U;
    call.output = output;
    call.output_rows = 2U;
    call.output_columns = 1U;
    call.output_capacity = 2U;
    assert(dak_neurolink_execute_tensor(&call, &report) == DAK_NEUROLINK_HOST_RESOURCE_LIMIT);

    call.admission = make_admission(8U);
    call.admission.backend_preference = (uint32_t)DAK_NEURO_BACKEND_GPU;
    assert(dak_neurolink_execute_tensor(&call, &report) == DAK_NEUROLINK_HOST_BACKEND_UNAVAILABLE);

    call.admission = make_admission(8U);
    call.a_columns = 3U;
    assert(dak_neurolink_execute_tensor(&call, &report) == DAK_NEUROLINK_HOST_TENSOR_FAILED);
    assert(report.tensor_status == (uint32_t)DAK_NEURO_SHAPE_MISMATCH);
}

int main(void) {
    test_matmul_execution();
    test_attention_execution();
    test_policy_and_shape_denials();
    puts("DAK_NEUROLINK_HOST:PASS");
    return 0;
}
