#include "dak_compute_pytyliki_provider.h"

#include "offline_tensor.h"

#include <stdint.h>
#include <string.h>

static int checked_multiply_size(size_t left, size_t right, size_t *result)
{
    if (result == NULL || (right != 0u && left > SIZE_MAX / right)) {
        return 0;
    }
    *result = left * right;
    return 1;
}

static int checked_add_size(size_t left, size_t right, size_t *result)
{
    if (result == NULL || left > SIZE_MAX - right) {
        return 0;
    }
    *result = left + right;
    return 1;
}

static DakCfStatus pytyliki_cpu_submit(
    void *provider_context,
    const DakCfJob *job,
    DakCfResult *result)
{
    DakCfPytylikiCpuContext *context = (DakCfPytylikiCpuContext *)provider_context;
    DakCfMatmulF32Request request;
    const unsigned char *input = NULL;
    const float *left_data = NULL;
    const float *right_data = NULL;
    float *output_data = NULL;
    size_t left_elements = 0u;
    size_t right_elements = 0u;
    size_t output_elements = 0u;
    size_t left_bytes = 0u;
    size_t right_bytes = 0u;
    size_t output_bytes = 0u;
    size_t input_payload_bytes = 0u;
    size_t expected_input_bytes = 0u;
    size_t total_bytes = 0u;
    pl_offline_tensor_const_f32 left;
    pl_offline_tensor_const_f32 right;
    pl_offline_tensor_f32 output;
    pl_offline_tensor_status tensor_status;

    if (context == NULL || job == NULL || result == NULL ||
        job->input == NULL || job->output == NULL) {
        return DAK_CF_INVALID_ARGUMENT;
    }
    if (job->operation != DAK_CF_JOB_MATMUL_F32) {
        return DAK_CF_UNSUPPORTED;
    }
    if ((job->required_capabilities &
         (DAK_CF_CAP_CPU_REFERENCE | DAK_CF_CAP_TENSOR)) !=
        (DAK_CF_CAP_CPU_REFERENCE | DAK_CF_CAP_TENSOR)) {
        return DAK_CF_PERMISSION;
    }
    if (job->input_bytes < sizeof(request)) {
        return DAK_CF_INVALID_ARGUMENT;
    }

    input = (const unsigned char *)job->input;
    (void)memcpy(&request, input, sizeof(request));
    if (request.abi_version != DAK_CF_MATMUL_F32_ABI_VERSION ||
        request.struct_size != (uint32_t)sizeof(request) ||
        request.rows == 0u || request.inner == 0u || request.columns == 0u ||
        request.reserved != 0u) {
        return DAK_CF_INVALID_ARGUMENT;
    }

    if (!checked_multiply_size((size_t)request.rows, (size_t)request.inner, &left_elements) ||
        !checked_multiply_size((size_t)request.inner, (size_t)request.columns, &right_elements) ||
        !checked_multiply_size((size_t)request.rows, (size_t)request.columns, &output_elements) ||
        left_elements > (size_t)DAK_CF_MATMUL_F32_MAX_ELEMENTS ||
        right_elements > (size_t)DAK_CF_MATMUL_F32_MAX_ELEMENTS ||
        output_elements > (size_t)DAK_CF_MATMUL_F32_MAX_ELEMENTS ||
        !checked_multiply_size(left_elements, sizeof(float), &left_bytes) ||
        !checked_multiply_size(right_elements, sizeof(float), &right_bytes) ||
        !checked_multiply_size(output_elements, sizeof(float), &output_bytes) ||
        !checked_add_size(left_bytes, right_bytes, &input_payload_bytes) ||
        !checked_add_size(sizeof(request), input_payload_bytes, &expected_input_bytes) ||
        !checked_add_size(input_payload_bytes, output_bytes, &total_bytes)) {
        return DAK_CF_CAPACITY;
    }

    if (job->input_bytes != expected_input_bytes ||
        job->output_capacity < output_bytes ||
        total_bytes > context->memory_budget_bytes) {
        return DAK_CF_CAPACITY;
    }

    left_data = (const float *)(const void *)(input + sizeof(request));
    right_data = left_data + left_elements;
    output_data = (float *)job->output;
    if (((uintptr_t)left_data % (uintptr_t)_Alignof(float)) != 0u ||
        ((uintptr_t)right_data % (uintptr_t)_Alignof(float)) != 0u ||
        ((uintptr_t)output_data % (uintptr_t)_Alignof(float)) != 0u) {
        return DAK_CF_INVALID_ARGUMENT;
    }

    left.data = left_data;
    left.rows = (size_t)request.rows;
    left.columns = (size_t)request.inner;
    left.stride = (size_t)request.inner;
    right.data = right_data;
    right.rows = (size_t)request.inner;
    right.columns = (size_t)request.columns;
    right.stride = (size_t)request.columns;
    output.data = output_data;
    output.rows = (size_t)request.rows;
    output.columns = (size_t)request.columns;
    output.stride = (size_t)request.columns;

    tensor_status = pl_offline_tensor_matmul_f32(left, right, output);
    if (tensor_status != PL_OFFLINE_TENSOR_OK) {
        return tensor_status == PL_OFFLINE_TENSOR_NUMERIC_RANGE
            ? DAK_CF_PROVIDER_ERROR : DAK_CF_INVALID_ARGUMENT;
    }

    result->output_bytes = output_bytes;
    result->provider_sequence = 1u;
    result->status_code = (uint32_t)DAK_CF_OK;
    return DAK_CF_OK;
}

DakCfStatus dak_cf_register_pytyliki_cpu(
    DakCfRegistry *registry,
    DakCfPytylikiCpuContext *context,
    uint32_t device_id,
    uint64_t memory_budget_bytes)
{
    DakCfDeviceDescriptor descriptor;

    if (registry == NULL || context == NULL || device_id == 0u ||
        memory_budget_bytes == 0u) {
        return DAK_CF_INVALID_ARGUMENT;
    }

    context->memory_budget_bytes = memory_budget_bytes;
    (void)memset(&descriptor, 0, sizeof(descriptor));
    descriptor.device_id = device_id;
    descriptor.bus = DAK_CF_BUS_HOST;
    descriptor.capabilities = DAK_CF_CAP_CPU_REFERENCE | DAK_CF_CAP_TENSOR;
    descriptor.memory_bytes = memory_budget_bytes;
    (void)strncpy(descriptor.name, "Pytyliki CPU", sizeof(descriptor.name) - 1u);
    descriptor.ops.abi_version = DAK_CF_ABI_VERSION;
    descriptor.ops.struct_size = (uint32_t)sizeof(descriptor.ops);
    descriptor.ops.submit = pytyliki_cpu_submit;
    descriptor.provider_context = context;

    return dak_cf_register_device(registry, &descriptor);
}
