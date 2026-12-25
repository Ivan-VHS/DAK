#include "dak/graphics/hardware_backend.h"

#include <stdbool.h>
#include <string.h>

#if defined(DAK_HAVE_VULKAN)
DakHwStatus dak_hw_vulkan_enumerate(DakHwDeviceInfo *, size_t, size_t *);
DakHwStatus dak_hw_vulkan_matmul(uint32_t, const DakHwMatmulRequest *, DakHwMatmulResult *);
#endif
#if defined(DAK_HAVE_D3D12)
DakHwStatus dak_hw_d3d12_enumerate(DakHwDeviceInfo *, size_t, size_t *);
DakHwStatus dak_hw_d3d12_matmul(uint32_t, const DakHwMatmulRequest *, DakHwMatmulResult *);
#endif

static bool request_valid(const DakHwMatmulRequest *request)
{
    uint64_t rows;
    uint64_t inner;
    uint64_t columns;
    const uint64_t maximum_elements = UINT64_C(16777216);

    if (request == NULL ||
        request->abi_version != DAK_HW_ABI_VERSION ||
        request->struct_size != (uint32_t)sizeof(*request) ||
        request->rows == 0U || request->inner == 0U || request->columns == 0U ||
        request->warmup_iterations > 100U ||
        request->measured_iterations == 0U ||
        request->measured_iterations > 100U ||
        request->allow_software_device > 1U) {
        return false;
    }

    rows = request->rows;
    inner = request->inner;
    columns = request->columns;
    return rows * inner <= maximum_elements &&
           inner * columns <= maximum_elements &&
           rows * columns <= maximum_elements;
}

DakHwStatus dak_hw_enumerate(
    DakHwBackend backend,
    DakHwDeviceInfo *devices,
    size_t device_capacity,
    size_t *device_count)
{
    DakHwDeviceInfo temporary[DAK_HW_MAX_DEVICES];
    size_t total_required = 0U;
    size_t written = 0U;
    DakHwStatus status;

    if (device_count == NULL ||
        (devices == NULL && device_capacity != 0U) ||
        backend < DAK_HW_BACKEND_ALL || backend > DAK_HW_BACKEND_D3D12) {
        return DAK_HW_INVALID_ARGUMENT;
    }
    *device_count = 0U;

    if (backend == DAK_HW_BACKEND_ALL || backend == DAK_HW_BACKEND_VULKAN) {
#if defined(DAK_HAVE_VULKAN)
        size_t found = 0U;
        status = dak_hw_vulkan_enumerate(temporary, DAK_HW_MAX_DEVICES, &found);
        if (status != DAK_HW_OK && status != DAK_HW_NO_DEVICE) return status;
        total_required += found;
        if (devices != NULL && written < device_capacity) {
            size_t copy_count = found;
            if (copy_count > device_capacity - written) {
                copy_count = device_capacity - written;
            }
            (void)memcpy(devices + written, temporary, copy_count * sizeof(*devices));
            written += copy_count;
        }
#else
        if (backend == DAK_HW_BACKEND_VULKAN) return DAK_HW_UNSUPPORTED;
#endif
    }

    if (backend == DAK_HW_BACKEND_ALL || backend == DAK_HW_BACKEND_D3D12) {
#if defined(DAK_HAVE_D3D12)
        size_t found = 0U;
        status = dak_hw_d3d12_enumerate(temporary, DAK_HW_MAX_DEVICES, &found);
        if (status != DAK_HW_OK && status != DAK_HW_NO_DEVICE) return status;
        total_required += found;
        if (devices != NULL && written < device_capacity) {
            size_t copy_count = found;
            if (copy_count > device_capacity - written) {
                copy_count = device_capacity - written;
            }
            (void)memcpy(devices + written, temporary, copy_count * sizeof(*devices));
            written += copy_count;
        }
#else
        if (backend == DAK_HW_BACKEND_D3D12) return DAK_HW_UNSUPPORTED;
#endif
    }

    *device_count = total_required;
    if (total_required == 0U) return DAK_HW_NO_DEVICE;
    if (devices != NULL && device_capacity < total_required) return DAK_HW_CAPACITY;
    return DAK_HW_OK;
}

DakHwStatus dak_hw_matmul_benchmark(
    DakHwBackend backend,
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    DakHwMatmulResult *result)
{
    if (!request_valid(request) || result == NULL ||
        (backend != DAK_HW_BACKEND_VULKAN && backend != DAK_HW_BACKEND_D3D12)) {
        return DAK_HW_INVALID_ARGUMENT;
    }

    (void)memset(result, 0, sizeof(*result));
    result->abi_version = DAK_HW_ABI_VERSION;
    result->struct_size = (uint32_t)sizeof(*result);
    result->backend = (uint32_t)backend;
    result->device_index = device_index;
    result->warmup_iterations = request->warmup_iterations;
    result->measured_iterations = request->measured_iterations;

    if (backend == DAK_HW_BACKEND_VULKAN) {
#if defined(DAK_HAVE_VULKAN)
        return dak_hw_vulkan_matmul(device_index, request, result);
#else
        return DAK_HW_UNSUPPORTED;
#endif
    }

    if (backend == DAK_HW_BACKEND_D3D12) {
#if defined(DAK_HAVE_D3D12)
        return dak_hw_d3d12_matmul(device_index, request, result);
#else
        return DAK_HW_UNSUPPORTED;
#endif
    }
    return DAK_HW_INVALID_ARGUMENT;
}

const char *dak_hw_status_name(DakHwStatus status)
{
    switch (status) {
    case DAK_HW_OK: return "ok";
    case DAK_HW_INVALID_ARGUMENT: return "invalid_argument";
    case DAK_HW_UNSUPPORTED: return "unsupported";
    case DAK_HW_NO_DEVICE: return "no_device";
    case DAK_HW_CAPACITY: return "capacity";
    case DAK_HW_DRIVER_ERROR: return "driver_error";
    case DAK_HW_DEVICE_LOST: return "device_lost";
    case DAK_HW_VALIDATION_FAILED: return "validation_failed";
    default: return "unknown";
    }
}

const char *dak_hw_backend_name(DakHwBackend backend)
{
    switch (backend) {
    case DAK_HW_BACKEND_ALL: return "all";
    case DAK_HW_BACKEND_VULKAN: return "vulkan";
    case DAK_HW_BACKEND_D3D12: return "d3d12";
    default: return "unknown";
    }
}

uint32_t dak_hw_compiled_backends(void)
{
    uint32_t backends = 0U;
#if defined(DAK_HAVE_VULKAN)
    backends |= (1U << DAK_HW_BACKEND_VULKAN);
#endif
#if defined(DAK_HAVE_D3D12)
    backends |= (1U << DAK_HW_BACKEND_D3D12);
#endif
    return backends;
}
