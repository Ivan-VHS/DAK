#include "dak_compute_pytyliki_provider.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 1; \
    } \
} while (0)

static int test_real_pytyliki_provider_dispatch(void)
{
    DakCfRegistry registry;
    DakCfPytylikiCpuContext provider_context = { 0u };
    DakCfMatmulF32Request request = {
        DAK_CF_MATMUL_F32_ABI_VERSION,
        (uint32_t)sizeof(DakCfMatmulF32Request),
        2u, 3u, 2u, 0u
    };
    union {
        max_align_t alignment;
        unsigned char bytes[sizeof(DakCfMatmulF32Request) + 12u * sizeof(float)];
    } input_storage;
    const float left[] = { 1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F };
    const float right[] = { 7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F };
    float output[] = { 0.0F, 0.0F, 0.0F, 0.0F };
    float *input_floats = NULL;
    DakCfJob job;
    DakCfResult result;
    uint32_t selected_device_id = 0u;

    dak_cf_registry_init(&registry);
    CHECK(dak_cf_register_pytyliki_cpu(&registry, &provider_context, 91u,
                                      UINT64_C(1024) * 1024u) == DAK_CF_OK);

    (void)memset(&input_storage, 0, sizeof(input_storage));
    (void)memcpy(input_storage.bytes, &request, sizeof(request));
    input_floats = (float *)(void *)(input_storage.bytes + sizeof(request));
    (void)memcpy(input_floats, left, sizeof(left));
    (void)memcpy(input_floats + 6u, right, sizeof(right));

    (void)memset(&job, 0, sizeof(job));
    job.abi_version = DAK_CF_ABI_VERSION;
    job.struct_size = (uint32_t)sizeof(job);
    job.operation = DAK_CF_JOB_MATMUL_F32;
    job.tenant_id = 7u;
    job.required_capabilities = DAK_CF_CAP_CPU_REFERENCE | DAK_CF_CAP_TENSOR;
    job.input = input_storage.bytes;
    job.input_bytes = sizeof(request) + sizeof(left) + sizeof(right);
    job.output = output;
    job.output_capacity = sizeof(output);

    CHECK(dak_cf_submit(&registry, &job, &result, &selected_device_id) == DAK_CF_OK);
    CHECK(selected_device_id == 91u);
    CHECK(result.output_bytes == sizeof(output));
    CHECK(result.status_code == (uint32_t)DAK_CF_OK);
    CHECK(output[0] == 58.0F && output[1] == 64.0F);
    CHECK(output[2] == 139.0F && output[3] == 154.0F);
    return 0;
}

static int test_provider_rejects_invalid_packet_and_excessive_budget(void)
{
    DakCfRegistry registry;
    DakCfPytylikiCpuContext provider_context = { 0u };
    DakCfMatmulF32Request request = {
        DAK_CF_MATMUL_F32_ABI_VERSION,
        (uint32_t)sizeof(DakCfMatmulF32Request),
        1u, 1u, 1u, 0u
    };
    union {
        max_align_t alignment;
        unsigned char bytes[sizeof(DakCfMatmulF32Request) + 2u * sizeof(float)];
    } input_storage;
    float *values = NULL;
    float output = 0.0F;
    DakCfJob job;
    DakCfResult result;
    uint32_t selected_device_id = 0u;

    dak_cf_registry_init(&registry);
    CHECK(dak_cf_register_pytyliki_cpu(&registry, &provider_context, 92u,
                                      (uint64_t)sizeof(input_storage)) == DAK_CF_OK);
    (void)memcpy(input_storage.bytes, &request, sizeof(request));
    values = (float *)(void *)(input_storage.bytes + sizeof(request));
    values[0] = 2.0F;
    values[1] = 3.0F;

    (void)memset(&job, 0, sizeof(job));
    job.abi_version = DAK_CF_ABI_VERSION;
    job.struct_size = (uint32_t)sizeof(job);
    job.operation = DAK_CF_JOB_MATMUL_F32;
    job.tenant_id = 1u;
    job.required_capabilities = DAK_CF_CAP_CPU_REFERENCE | DAK_CF_CAP_TENSOR;
    job.input = input_storage.bytes;
    job.input_bytes = sizeof(input_storage.bytes);
    job.output = &output;
    job.output_capacity = sizeof(output);

    CHECK(dak_cf_submit(&registry, &job, &result, &selected_device_id) == DAK_CF_CAPACITY);

    request.reserved = 1u;
    (void)memcpy(input_storage.bytes, &request, sizeof(request));
    job.input_bytes = sizeof(DakCfMatmulF32Request) + 2u * sizeof(float);
    provider_context.memory_budget_bytes = UINT64_C(1024);
    CHECK(dak_cf_submit(&registry, &job, &result, &selected_device_id) == DAK_CF_INVALID_ARGUMENT);
    return 0;
}

int main(void)
{
    CHECK(test_real_pytyliki_provider_dispatch() == 0);
    CHECK(test_provider_rejects_invalid_packet_and_excessive_budget() == 0);
    (void)puts("DAK Pytyliki CPU provider contracts passed.");
    return 0;
}
