#include "dak_compute_hardware_provider.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static DakCfStatus map_hardware_status(DakHwStatus status)
{
    switch (status) {
    case DAK_HW_OK: return DAK_CF_OK;
    case DAK_HW_INVALID_ARGUMENT: return DAK_CF_INVALID_ARGUMENT;
    case DAK_HW_UNSUPPORTED: return DAK_CF_UNSUPPORTED;
    case DAK_HW_NO_DEVICE: return DAK_CF_NOT_FOUND;
    case DAK_HW_CAPACITY: return DAK_CF_CAPACITY;
    case DAK_HW_DEVICE_LOST:
    case DAK_HW_DRIVER_ERROR:
    case DAK_HW_VALIDATION_FAILED:
    default: return DAK_CF_PROVIDER_ERROR;
    }
}

static DakCfStatus hardware_submit(
    void *provider_context,
    const DakCfJob *job,
    DakCfResult *result)
{
    DakCfHardwareDeviceContext *context =
        (DakCfHardwareDeviceContext *)provider_context;
    DakCfHardwareMatmulRequest request;
    DakHwMatmulRequest hardware_request;
    DakHwMatmulResult hardware_result;
    const unsigned char *packet = NULL;
    const float *left = NULL;
    const float *right = NULL;
    float *output = NULL;
    size_t left_elements = 0U;
    size_t right_elements = 0U;
    size_t output_elements = 0U;
    size_t input_elements = 0U;
    size_t expected_input_bytes = 0U;
    size_t output_bytes = 0U;
    uint64_t required_capabilities =
        DAK_CF_CAP_GPU | DAK_CF_CAP_COMPUTE | DAK_CF_CAP_TENSOR | DAK_CF_CAP_FP32;
    DakHwStatus hardware_status;

    if (context == NULL || job == NULL || result == NULL ||
        job->input == NULL || job->output == NULL) {
        return DAK_CF_INVALID_ARGUMENT;
    }
    if (job->operation != DAK_CF_HARDWARE_MATMUL_F32) {
        return DAK_CF_UNSUPPORTED;
    }
    if ((job->required_capabilities & required_capabilities) != required_capabilities) {
        return DAK_CF_PERMISSION;
    }
    if (job->input_bytes < sizeof(request)) return DAK_CF_INVALID_ARGUMENT;

    packet = (const unsigned char *)job->input;
    (void)memcpy(&request, packet, sizeof(request));
    if (request.abi_version != DAK_CF_HARDWARE_MATMUL_ABI_VERSION ||
        request.struct_size != (uint32_t)sizeof(request) ||
        request.rows == 0U || request.inner == 0U || request.columns == 0U ||
        request.reserved != 0U) {
        return DAK_CF_INVALID_ARGUMENT;
    }

    left_elements = (size_t)request.rows * (size_t)request.inner;
    right_elements = (size_t)request.inner * (size_t)request.columns;
    output_elements = (size_t)request.rows * (size_t)request.columns;
    if (left_elements > (size_t)DAK_CF_HARDWARE_MAX_ELEMENTS ||
        right_elements > (size_t)DAK_CF_HARDWARE_MAX_ELEMENTS ||
        output_elements > (size_t)DAK_CF_HARDWARE_MAX_ELEMENTS) {
        return DAK_CF_CAPACITY;
    }

    if (left_elements > SIZE_MAX - right_elements) return DAK_CF_CAPACITY;
    input_elements = left_elements + right_elements;
    if (input_elements > (SIZE_MAX - sizeof(request)) / sizeof(float) ||
        output_elements > SIZE_MAX / sizeof(float)) {
        return DAK_CF_CAPACITY;
    }
    expected_input_bytes = sizeof(request) + input_elements * sizeof(float);
    output_bytes = output_elements * sizeof(float);

    if (job->input_bytes != expected_input_bytes ||
        job->output_capacity < output_bytes ||
        expected_input_bytes + output_bytes > context->memory_budget_bytes) {
        return DAK_CF_CAPACITY;
    }

    left = (const float *)(const void *)(packet + sizeof(request));
    right = left + left_elements;
    output = (float *)job->output;
    if (((uintptr_t)left % (uintptr_t)_Alignof(float)) != 0U ||
        ((uintptr_t)right % (uintptr_t)_Alignof(float)) != 0U ||
        ((uintptr_t)output % (uintptr_t)_Alignof(float)) != 0U) {
        return DAK_CF_INVALID_ARGUMENT;
    }

    (void)memset(&hardware_request, 0, sizeof(hardware_request));
    hardware_request.abi_version = DAK_HW_ABI_VERSION;
    hardware_request.struct_size = (uint32_t)sizeof(hardware_request);
    hardware_request.rows = request.rows;
    hardware_request.inner = request.inner;
    hardware_request.columns = request.columns;
    hardware_request.warmup_iterations = 0U;
    hardware_request.measured_iterations = 1U;
    hardware_request.allow_software_device = 0U;

    (void)memset(&hardware_result, 0, sizeof(hardware_result));
    hardware_status = dak_hw_matmul_f32(
        (DakHwBackend)context->device.backend,
        context->device.device_index,
        &hardware_request,
        left, left_elements,
        right, right_elements,
        output, output_elements,
        &hardware_result);
    if (hardware_status != DAK_HW_OK) return map_hardware_status(hardware_status);

    if (context->next_sequence != UINT64_MAX) context->next_sequence += 1U;
    result->output_bytes = output_bytes;
    result->provider_sequence = context->next_sequence;
    result->status_code = (uint32_t)DAK_CF_OK;
    return DAK_CF_OK;
}

static uint32_t make_device_id(const DakHwDeviceInfo *device)
{
    const uint32_t backend_tag = (uint32_t)device->backend & UINT32_C(0x0f);
    const uint32_t index_tag = (device->device_index + 1U) & UINT32_C(0x00ffffff);
    return (backend_tag << 24U) | index_tag;
}

DakCfStatus dak_cf_register_hardware_devices(
    DakCfRegistry *registry,
    DakCfHardwareDeviceContext *contexts,
    size_t context_capacity,
    size_t *registered_count)
{
    DakHwDeviceInfo devices[DAK_HW_MAX_DEVICES * 2U];
    size_t device_count = 0U;
    size_t accepted_count = 0U;
    size_t context_index = 0U;
    DakHwStatus status;

    if (registry == NULL || contexts == NULL || registered_count == NULL ||
        registry->count > DAK_CF_MAX_DEVICES) {
        return DAK_CF_INVALID_ARGUMENT;
    }
    *registered_count = 0U;

    status = dak_hw_enumerate(
        DAK_HW_BACKEND_ALL, devices,
        sizeof(devices) / sizeof(devices[0]), &device_count);
    if (status == DAK_HW_NO_DEVICE) return DAK_CF_NOT_FOUND;
    if (status != DAK_HW_OK) return map_hardware_status(status);

    for (size_t i = 0U; i < device_count; ++i) {
        const DakHwDeviceInfo *device = &devices[i];
        const uint64_t local_memory =
            ((device->flags & DAK_HW_DEVICE_MEMORY_BUDGET_VALID) != 0U &&
             device->local_memory_budget_bytes > device->local_memory_usage_bytes)
                ? device->local_memory_budget_bytes - device->local_memory_usage_bytes
                : device->device_local_memory_bytes;
        if ((device->flags & DAK_HW_DEVICE_SOFTWARE) != 0U ||
            (device->queue_capabilities & DAK_HW_QUEUE_COMPUTE) == 0U ||
            local_memory == 0U) {
            continue;
        }
        ++accepted_count;
    }

    if (accepted_count == 0U) return DAK_CF_NOT_FOUND;
    if (accepted_count > context_capacity ||
        accepted_count > (size_t)(DAK_CF_MAX_DEVICES - registry->count)) {
        return DAK_CF_CAPACITY;
    }

    for (size_t i = 0U; i < device_count; ++i) {
        const DakHwDeviceInfo *device = &devices[i];
        DakCfHardwareDeviceContext *context = NULL;
        DakCfDeviceDescriptor descriptor;
        const uint64_t local_memory =
            ((device->flags & DAK_HW_DEVICE_MEMORY_BUDGET_VALID) != 0U &&
             device->local_memory_budget_bytes > device->local_memory_usage_bytes)
                ? device->local_memory_budget_bytes - device->local_memory_usage_bytes
                : device->device_local_memory_bytes;
        uint32_t device_id = 0U;
        const DakCfDeviceDescriptor *existing = NULL;

        if ((device->flags & DAK_HW_DEVICE_SOFTWARE) != 0U ||
            (device->queue_capabilities & DAK_HW_QUEUE_COMPUTE) == 0U ||
            local_memory == 0U) {
            continue;
        }

        device_id = make_device_id(device);
        if (dak_cf_find_device(registry, device_id, &existing) == DAK_CF_OK) {
            return DAK_CF_INVALID_ARGUMENT;
        }

        context = &contexts[context_index];
        (void)memset(context, 0, sizeof(*context));
        context->device = *device;
        context->memory_budget_bytes = local_memory;
        context->next_sequence = 0U;

        (void)memset(&descriptor, 0, sizeof(descriptor));
        descriptor.device_id = device_id;
        descriptor.vendor_id = (uint16_t)device->vendor_id;
        descriptor.product_id = (uint16_t)device->device_id;
        descriptor.bus = (device->flags &
            (DAK_HW_DEVICE_PCI_LOCATION_VALID |
             DAK_HW_DEVICE_PCI_LOCATION_PARTIAL)) != 0U
            ? DAK_CF_BUS_PCI : DAK_CF_BUS_GRAPHICS_API;
        descriptor.capabilities = DAK_CF_CAP_GPU | DAK_CF_CAP_COMPUTE |
                                  DAK_CF_CAP_TENSOR | DAK_CF_CAP_FP32;
        descriptor.memory_bytes = local_memory;
        (void)snprintf(descriptor.name, sizeof(descriptor.name), "%s GPU %u",
                       device->backend == DAK_HW_BACKEND_VULKAN ? "Vulkan" : "D3D12",
                       device->device_index);
        descriptor.ops.abi_version = DAK_CF_ABI_VERSION;
        descriptor.ops.struct_size = (uint32_t)sizeof(descriptor.ops);
        descriptor.ops.submit = hardware_submit;
        descriptor.provider_context = context;

        status = dak_cf_register_device(registry, &descriptor);
        if (status != DAK_CF_OK) return status;
        ++context_index;
    }

    *registered_count = context_index;
    return DAK_CF_OK;
}
