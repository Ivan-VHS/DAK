#include "dak/graphics/hardware_backend.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_backend_names_and_flags(void)
{
    assert(strcmp(dak_hw_backend_name(DAK_HW_BACKEND_VULKAN), "vulkan") == 0);
    assert(strcmp(dak_hw_backend_name(DAK_HW_BACKEND_D3D12), "d3d12") == 0);
    assert(strcmp(dak_hw_status_name(DAK_HW_VALIDATION_FAILED), "validation_failed") == 0);
    assert((dak_hw_compiled_backends() & ~(1u << DAK_HW_BACKEND_VULKAN) &
            ~(1u << DAK_HW_BACKEND_D3D12)) == 0u);
}

static void test_invalid_requests_are_rejected_before_driver_calls(void)
{
    DakHwMatmulRequest request;
    DakHwMatmulResult result;
    (void)memset(&request, 0, sizeof(request));
    (void)memset(&result, 0, sizeof(result));

    assert(dak_hw_matmul_benchmark(
        DAK_HW_BACKEND_VULKAN, 0u, &request, &result) == DAK_HW_INVALID_ARGUMENT);

    request.abi_version = DAK_HW_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.rows = 16u;
    request.inner = 16u;
    request.columns = 16u;
    request.measured_iterations = 1u;
    request.allow_software_device = 0u;

    assert(dak_hw_matmul_benchmark(
        DAK_HW_BACKEND_ALL, 0u, &request, &result) == DAK_HW_INVALID_ARGUMENT);

    request.measured_iterations = 0u;
    assert(dak_hw_matmul_benchmark(
        DAK_HW_BACKEND_VULKAN, 0u, &request, &result) == DAK_HW_INVALID_ARGUMENT);

    request.measured_iterations = 1u;
    request.inner = 16777217u;
    assert(dak_hw_matmul_benchmark(
        DAK_HW_BACKEND_D3D12, 0u, &request, &result) == DAK_HW_INVALID_ARGUMENT);

    request.inner = 16u;
    request.allow_software_device = 2u;
    assert(dak_hw_matmul_benchmark(
        DAK_HW_BACKEND_VULKAN, 0u, &request, &result) == DAK_HW_INVALID_ARGUMENT);
}

static void test_caller_buffer_matmul_validation(void)
{
    DakHwMatmulRequest request;
    DakHwMatmulResult result;
    const float left[] = { 1.0F, 2.0F, 3.0F, 4.0F };
    const float right[] = { 5.0F, 6.0F, 7.0F, 8.0F };
    float output[] = { 0.0F, 0.0F, 0.0F, 0.0F };

    (void)memset(&request, 0, sizeof(request));
    (void)memset(&result, 0, sizeof(result));
    request.abi_version = DAK_HW_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.rows = 2U;
    request.inner = 2U;
    request.columns = 2U;
    request.measured_iterations = 1U;

    assert(dak_hw_matmul_f32(DAK_HW_BACKEND_VULKAN, 0U, &request,
        left, 3U, right, 4U, output, 4U, &result) == DAK_HW_CAPACITY);
    assert(dak_hw_matmul_f32(DAK_HW_BACKEND_VULKAN, 0U, &request,
        left, 4U, right, 4U, left, 4U, &result) == DAK_HW_INVALID_ARGUMENT);
    assert(dak_hw_matmul_f32(DAK_HW_BACKEND_ALL, 0U, &request,
        left, 4U, right, 4U, output, 4U, &result) == DAK_HW_INVALID_ARGUMENT);
    assert(dak_hw_matmul_f32(DAK_HW_BACKEND_VULKAN, 0U, &request,
        NULL, 4U, right, 4U, output, 4U, &result) == DAK_HW_INVALID_ARGUMENT);
}

static void test_enumeration_argument_validation(void)
{
    size_t count = 0u;
    DakHwDeviceInfo devices[2];
    assert(dak_hw_enumerate(DAK_HW_BACKEND_ALL, NULL, 1U, &count) ==
           DAK_HW_INVALID_ARGUMENT);
    assert(dak_hw_enumerate((DakHwBackend)99, devices, 2U, &count) ==
           DAK_HW_INVALID_ARGUMENT);
    assert(dak_hw_enumerate(DAK_HW_BACKEND_ALL, devices, 2U, NULL) ==
           DAK_HW_INVALID_ARGUMENT);
}

int main(void)
{
    test_backend_names_and_flags();
    test_invalid_requests_are_rejected_before_driver_calls();
    test_enumeration_argument_validation();
    test_caller_buffer_matmul_validation();
    (void)puts("DAK hardware backend ABI contracts passed.");
    return 0;
}
