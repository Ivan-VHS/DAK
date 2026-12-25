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
    (void)puts("DAK hardware backend ABI contracts passed.");
    return 0;
}
