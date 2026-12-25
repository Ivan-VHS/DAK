#include "dak/graphics/hardware_backend.h"

#include <cstring>
#include <limits>

#if defined(DAK_HAVE_VULKAN)
DakHwStatus dak_hw_vulkan_enumerate(
    DakHwDeviceInfo *devices, size_t capacity, size_t *count);
DakHwStatus dak_hw_vulkan_matmul(
    uint32_t device_index, const DakHwMatmulRequest *request,
    DakHwMatmulResult *result);
#endif

#if defined(DAK_HAVE_D3D12)
DakHwStatus dak_hw_d3d12_enumerate(
    DakHwDeviceInfo *devices, size_t capacity, size_t *count);
DakHwStatus dak_hw_d3d12_matmul(
    uint32_t device_index, const DakHwMatmulRequest *request,
    DakHwMatmulResult *result);
#endif

namespace {

bool valid_request(const DakHwMatmulRequest *request)
{
    if (request == nullptr ||
        request->abi_version != DAK_HW_ABI_VERSION ||
        request->struct_size != static_cast<uint32_t>(sizeof(*request)) ||
        request->rows == 0U || request->inner == 0U ||
        request->columns == 0U ||
        request->warmup_iterations > 100U ||
        request->measured_iterations == 0U ||
        request->measured_iterations > 100U ||
        request->allow_software_device > 1U) {
        return false;
    }

    const uint64_t rows = request->rows;
    const uint64_t inner = request->inner;
    const uint64_t columns = request->columns;
    const uint64_t maximum_elements = UINT64_C(16777216);
    if (rows * inner > maximum_elements ||
        inner * columns > maximum_elements ||
        rows * columns > maximum_elements) {
        return false;
    }
    return true;
}

void copy_devices(
    const DakHwDeviceInfo *source, size_t source_count,
    DakHwDeviceInfo *destination, size_t destination_capacity,
    size_t *written)
{
    const size_t available = destination_capacity > *written
        ? destination_capacity - *written : 0U;
    const size_t amount = source_count < available ? source_count : available;
    if (amount != 0U) {
        std::memcpy(destination + *written, source, amount * sizeof(*source));
        *written += amount;
    }
}

} // namespace

extern "C" DakHwStatus dak_hw_enumerate(
    DakHwBackend backend,
    DakHwDeviceInfo *devices,
    size_t device_capacity,
    size_t *device_count)
{
    DakHwDeviceInfo temporary[DAK_HW_MAX_DEVICES] = {};
    size_t total = 0U;
    size_t current = 0U;
    DakHwStatus status = DAK_HW_OK;

    if (device_count == nullptr ||
        (devices == nullptr && device_capacity != 0U) ||
        backend < DAK_HW_BACKEND_ALL || backend > DAK_HW_BACKEND_D3D12) {
        return DAK_HW_INVALID_ARGUMENT;
    }
    *device_count = 0U;

    if (backend == DAK_HW_BACKEND_ALL || backend == DAK_HW_BACKEND_VULKAN) {
#if defined(DAK_HAVE_VULKAN)
        status = dak_hw_vulkan_enumerate(
            temporary, DAK_HW_MAX_DEVICES, &current);
        if (status != DAK_HW_OK && status != DAK_HW_NO_DEVICE) return status;
        if (devices != nullptr) copy_devices(temporary, current, devices, device_capacity, &total);
        else total += current;
#else
        if (backend == DAK_HW_BACKEND_VULKAN) return DAK_HW_UNSUPPORTED;
#endif
    }

    if (backend == DAK_HW_BACKEND_ALL || backend == DAK_HW_BACKEND_D3D12) {
#if defined(DAK_HAVE_D3D12)
        current = 0U;
        status = dak_hw_d3d12_enumerate(
            temporary, DAK_HW_MAX_DEVICES, &current);
        if (status != DAK_HW_OK && status != DAK_HW_NO_DEVICE) return status;
        if (devices != nullptr) copy_devices(temporary, current, devices, device_capacity, &total);
        else total += current;
#else
        if (backend == DAK_HW_BACKEND_D3D12) return DAK_HW_UNSUPPORTED;
#endif
    }

    *device_count = total;
    if (total == 0U) return DAK_HW_NO_DEVICE;
    if (devices != nullptr && device_capacity < total) return DAK_HW_CAPACITY;
    return DAK_HW_OK;
}

extern "C" DakHwStatus dak_hw_matmul_benchmark(
    DakHwBackend backend,
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    DakHwMatmulResult *result)
{
    if (!valid_request(request) || result == nullptr ||
        (backend != DAK_HW_BACKEND_VULKAN && backend != DAK_HW_BACKEND_D3D12)) {
        return DAK_HW_INVALID_ARGUMENT;
    }

    std::memset(result, 0, sizeof(*result));
    result->abi_version = DAK_HW_ABI_VERSION;
    result->struct_size = static_cast<uint32_t>(sizeof(*result));
    result->backend = static_cast<uint32_t>(backend);
    result->device_index = device_index;
    result->warmup_iterations = request->warmup_iterations;
    result->measured_iterations = request->measured_iterations;

    switch (backend) {
    case DAK_HW_BACKEND_VULKAN:
#if defined(DAK_HAVE_VULKAN)
        return dak_hw_vulkan_matmul(device_index, request, result);
#else
        return DAK_HW_UNSUPPORTED;
#endif
    case DAK_HW_BACKEND_D3D12:
#if defined(DAK_HAVE_D3D12)
        return dak_hw_d3d12_matmul(device_index, request, result);
#else
        return DAK_HW_UNSUPPORTED;
#endif
    default:
        return DAK_HW_INVALID_ARGUMENT;
    }
}

extern "C" const char *dak_hw_status_name(DakHwStatus status)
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

extern "C" const char *dak_hw_backend_name(DakHwBackend backend)
{
    switch (backend) {
    case DAK_HW_BACKEND_ALL: return "all";
    case DAK_HW_BACKEND_VULKAN: return "vulkan";
    case DAK_HW_BACKEND_D3D12: return "d3d12";
    default: return "unknown";
    }
}

extern "C" uint32_t dak_hw_compiled_backends(void)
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
