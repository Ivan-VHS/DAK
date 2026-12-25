#include "dak/graphics/hardware_backend.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(DAK_HAVE_VULKAN)
DakHwStatus dak_hw_vulkan_enumerate(DakHwDeviceInfo *devices, size_t capacity, size_t *count);
DakHwStatus dak_hw_vulkan_matmul(
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    const float *left,
    const float *right,
    float *output,
    DakHwMatmulResult *result);
#endif

#if defined(DAK_HAVE_D3D12)
DakHwStatus dak_hw_d3d12_enumerate(DakHwDeviceInfo *devices, size_t capacity, size_t *count);
DakHwStatus dak_hw_d3d12_matmul(
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    const float *left,
    const float *right,
    float *output,
    DakHwMatmulResult *result);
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

static bool ranges_overlap(
    const void *left,
    size_t left_bytes,
    const void *right,
    size_t right_bytes)
{
    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_bytes > UINTPTR_MAX - left_start ||
        right_bytes > UINTPTR_MAX - right_start) {
        return true;
    }
    left_end = left_start + left_bytes;
    right_end = right_start + right_bytes;
    return left_start < right_end && right_start < left_end;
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

DakHwStatus dak_hw_matmul_f32(
    DakHwBackend backend,
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    const float *left,
    size_t left_elements,
    const float *right,
    size_t right_elements,
    float *output,
    size_t output_elements,
    DakHwMatmulResult *result)
{
    size_t required_left;
    size_t required_right;
    size_t required_output;
    size_t left_bytes;
    size_t right_bytes;
    size_t output_bytes;

    if (!request_valid(request) || result == NULL ||
        left == NULL || right == NULL || output == NULL ||
        (backend != DAK_HW_BACKEND_VULKAN && backend != DAK_HW_BACKEND_D3D12)) {
        return DAK_HW_INVALID_ARGUMENT;
    }

    required_left = (size_t)request->rows * (size_t)request->inner;
    required_right = (size_t)request->inner * (size_t)request->columns;
    required_output = (size_t)request->rows * (size_t)request->columns;
    if (left_elements < required_left ||
        right_elements < required_right ||
        output_elements < required_output) {
        return DAK_HW_CAPACITY;
    }
    if (((uintptr_t)left % (uintptr_t)_Alignof(float)) != 0U ||
        ((uintptr_t)right % (uintptr_t)_Alignof(float)) != 0U ||
        ((uintptr_t)output % (uintptr_t)_Alignof(float)) != 0U) {
        return DAK_HW_INVALID_ARGUMENT;
    }

    left_bytes = required_left * sizeof(float);
    right_bytes = required_right * sizeof(float);
    output_bytes = required_output * sizeof(float);
    if (ranges_overlap(left, left_bytes, output, output_bytes) ||
        ranges_overlap(right, right_bytes, output, output_bytes)) {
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
        return dak_hw_vulkan_matmul(device_index, request, left, right, output, result);
#else
        return DAK_HW_UNSUPPORTED;
#endif
    }

    if (backend == DAK_HW_BACKEND_D3D12) {
#if defined(DAK_HAVE_D3D12)
        return dak_hw_d3d12_matmul(device_index, request, left, right, output, result);
#else
        return DAK_HW_UNSUPPORTED;
#endif
    }
    return DAK_HW_INVALID_ARGUMENT;
}

DakHwStatus dak_hw_matmul_benchmark(
    DakHwBackend backend,
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    DakHwMatmulResult *result)
{
    size_t left_elements;
    size_t right_elements;
    size_t output_elements;
    float *left = NULL;
    float *right = NULL;
    float *output = NULL;
    DakHwStatus status = DAK_HW_DRIVER_ERROR;

    if (!request_valid(request) || result == NULL ||
        (backend != DAK_HW_BACKEND_VULKAN && backend != DAK_HW_BACKEND_D3D12)) {
        return DAK_HW_INVALID_ARGUMENT;
    }

    left_elements = (size_t)request->rows * (size_t)request->inner;
    right_elements = (size_t)request->inner * (size_t)request->columns;
    output_elements = (size_t)request->rows * (size_t)request->columns;
    left = (float *)malloc(left_elements * sizeof(float));
    right = (float *)malloc(right_elements * sizeof(float));
    output = (float *)malloc(output_elements * sizeof(float));
    if (left == NULL || right == NULL || output == NULL) {
        free(left);
        free(right);
        free(output);
        return DAK_HW_CAPACITY;
    }

    for (size_t i = 0U; i < left_elements; ++i) {
        const int value = (int)((i * 13U) % 31U) - 15;
        left[i] = (float)value / 31.0F;
    }
    for (size_t i = 0U; i < right_elements; ++i) {
        const int value = (int)((i * 7U) % 29U) - 14;
        right[i] = (float)value / 29.0F;
    }

    status = dak_hw_matmul_f32(
        backend, device_index, request,
        left, left_elements, right, right_elements,
        output, output_elements, result);

    free(left);
    free(right);
    free(output);
    return status;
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
