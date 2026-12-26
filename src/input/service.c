#include "dak/input/service.h"

#include <string.h>

static int principal_valid(const DakDesktopPrincipal *principal)
{
    return principal != NULL && principal->process_id != 0U &&
        principal->process_generation != 0U && principal->reserved == 0U &&
        (principal->flags & DAK_DESKTOP_PRINCIPAL_IN_INTERRUPT) == 0U;
}

static void flush_events(dak_input_service *service)
{
    dak_input_event event;
    while (dak_input_queue_pop(&service->queue, &event) == DAK_INPUT_OK) {
        /* Retire queued input before handing focus to another session. */
    }
}

static dak_input_service_device *find_device(
    dak_input_service *service, uint32_t device_id, uint32_t generation)
{
    for (size_t i = 0U; i < DAK_INPUT_SERVICE_MAX_DEVICES; ++i) {
        dak_input_service_device *device = &service->devices[i];
        if (device->active != 0U && device->info.device_id == device_id &&
            device->info.generation == generation)
            return device;
    }
    return NULL;
}

dak_input_service_status dak_input_service_init(dak_input_service *service)
{
    if (service == NULL) return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    memset(service, 0, sizeof(*service));
    if (dak_input_queue_init(&service->queue, service->event_storage,
                             DAK_INPUT_SERVICE_QUEUE_CAPACITY) != DAK_INPUT_OK)
        return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    service->initialized = 1U;
    return DAK_INPUT_SERVICE_OK;
}

dak_input_service_status dak_input_service_set_focus(
    dak_input_service *service, const DakDesktopPrincipal *principal)
{
    if (service == NULL || service->initialized != 1U ||
        !principal_valid(principal))
        return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    if ((principal->capabilities & DAK_INPUT_CAP_WINDOW_CONTROL) == 0U ||
        (principal->flags & (DAK_DESKTOP_PRINCIPAL_SESSION_ACTIVE |
                             DAK_DESKTOP_PRINCIPAL_KERNEL_TASK)) == 0U)
        return DAK_INPUT_SERVICE_ACCESS_DENIED;
    flush_events(service);
    service->focused_task_id = principal->process_id;
    service->focused_generation = principal->process_generation;
    return DAK_INPUT_SERVICE_OK;
}

dak_input_service_status dak_input_service_clear_focus(
    dak_input_service *service, const DakDesktopPrincipal *principal)
{
    if (service == NULL || service->initialized != 1U ||
        !principal_valid(principal))
        return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    if (service->focused_task_id != principal->process_id ||
        service->focused_generation != principal->process_generation)
        return DAK_INPUT_SERVICE_ACCESS_DENIED;
    flush_events(service);
    service->focused_task_id = 0U;
    service->focused_generation = 0U;
    return DAK_INPUT_SERVICE_OK;
}

dak_input_service_status dak_input_service_register_device(
    dak_input_service *service, const dak_input_device_info *info,
    uint64_t driver_owner)
{
    size_t free_index = DAK_INPUT_SERVICE_MAX_DEVICES;
    dak_input_event event;
    if (service == NULL || service->initialized != 1U || info == NULL ||
        info->device_id == 0U || info->generation == 0U || driver_owner == 0U ||
        info->device_class < DAK_INPUT_DEVICE_KEYBOARD ||
        info->device_class > DAK_INPUT_DEVICE_BLUETOOTH || info->reserved != 0U)
        return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    for (size_t i = 0U; i < DAK_INPUT_SERVICE_MAX_DEVICES; ++i) {
        dak_input_service_device *device = &service->devices[i];
        if (device->active != 0U && device->info.device_id == info->device_id)
            return DAK_INPUT_SERVICE_DUPLICATE;
        if (device->active == 0U && free_index == DAK_INPUT_SERVICE_MAX_DEVICES)
            free_index = i;
    }
    if (free_index == DAK_INPUT_SERVICE_MAX_DEVICES)
        return DAK_INPUT_SERVICE_CAPACITY;
    service->devices[free_index].info = *info;
    service->devices[free_index].driver_owner = driver_owner;
    service->devices[free_index].active = 1U;

    memset(&event, 0, sizeof(event));
    event.device_id = info->device_id;
    event.timestamp_ns = 1U;
    event.type = DAK_INPUT_DEVICE_ADDED;
    if (dak_input_queue_push(&service->queue, &event) != DAK_INPUT_OK) {
        service->devices[free_index].active = 0U;
        return DAK_INPUT_SERVICE_QUEUE_FULL;
    }
    return DAK_INPUT_SERVICE_OK;
}

dak_input_service_status dak_input_service_remove_device(
    dak_input_service *service, uint32_t device_id, uint32_t generation,
    uint64_t driver_owner)
{
    dak_input_service_device *device;
    dak_input_event event;
    if (service == NULL || service->initialized != 1U ||
        device_id == 0U || generation == 0U || driver_owner == 0U)
        return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    device = find_device(service, device_id, generation);
    if (device == NULL) return DAK_INPUT_SERVICE_NOT_FOUND;
    if (device->driver_owner != driver_owner) return DAK_INPUT_SERVICE_ACCESS_DENIED;
    memset(&event, 0, sizeof(event));
    event.device_id = device_id;
    event.timestamp_ns = 1U;
    event.type = DAK_INPUT_DEVICE_REMOVED;
    if (dak_input_queue_push(&service->queue, &event) != DAK_INPUT_OK)
        return DAK_INPUT_SERVICE_QUEUE_FULL;
    memset(device, 0, sizeof(*device));
    return DAK_INPUT_SERVICE_OK;
}

dak_input_service_status dak_input_service_publish(
    dak_input_service *service, const dak_input_event *event)
{
    if (service == NULL || service->initialized != 1U || event == NULL)
        return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    if (find_device(service, event->device_id, UINT32_MAX) != NULL)
        return DAK_INPUT_SERVICE_BAD_DEVICE;
    {
        int found = 0;
        for (size_t i = 0U; i < DAK_INPUT_SERVICE_MAX_DEVICES; ++i) {
            if (service->devices[i].active != 0U &&
                service->devices[i].info.device_id == event->device_id) {
                found = 1;
                break;
            }
        }
        if (found == 0) return DAK_INPUT_SERVICE_BAD_DEVICE;
    }
    if (service->focused_task_id == 0U) return DAK_INPUT_SERVICE_NO_FOCUS;
    return dak_input_queue_push(&service->queue, event) == DAK_INPUT_OK
        ? DAK_INPUT_SERVICE_OK : DAK_INPUT_SERVICE_QUEUE_FULL;
}

dak_input_service_status dak_input_service_read(
    dak_input_service *service, const DakDesktopPrincipal *principal,
    dak_input_event *event_out)
{
    dak_input_status status;
    if (service == NULL || service->initialized != 1U ||
        event_out == NULL || !principal_valid(principal))
        return DAK_INPUT_SERVICE_INVALID_ARGUMENT;
    if ((principal->capabilities & DAK_INPUT_CAP_DEVICE_READ) == 0U ||
        principal->process_id != service->focused_task_id ||
        principal->process_generation != service->focused_generation)
        return DAK_INPUT_SERVICE_ACCESS_DENIED;
    status = dak_input_queue_pop(&service->queue, event_out);
    if (status == DAK_INPUT_QUEUE_EMPTY) return DAK_INPUT_SERVICE_QUEUE_EMPTY;
    return status == DAK_INPUT_OK
        ? DAK_INPUT_SERVICE_OK : DAK_INPUT_SERVICE_INVALID_ARGUMENT;
}

int dak_input_service_provider_dispatch(
    void *context, uint16_t feature_id,
    const DakDesktopPrincipal *principal,
    const void *input, size_t input_size,
    void *output, size_t output_capacity, size_t *output_size)
{
    dak_input_service *service = (dak_input_service *)context;
    dak_input_event event;
    dak_input_service_status status;
    if (service == NULL || feature_id != DAK_INPUT_FEATURE_READ_EVENTS ||
        principal == NULL || input_size != 0U || input != NULL ||
        output == NULL || output_size == NULL ||
        output_capacity < sizeof(event))
        return -1;
    *output_size = 0U;
    status = dak_input_service_read(service, principal, &event);
    if (status == DAK_INPUT_SERVICE_QUEUE_EMPTY) return 0;
    if (status != DAK_INPUT_SERVICE_OK) return -1;
    memcpy(output, &event, sizeof(event));
    *output_size = sizeof(event);
    return 0;
}

DakDesktopStatus dak_input_service_register_provider(
    dak_input_service *service, DakDesktopRegistry *registry)
{
    DakDesktopProvider provider;
    if (service == NULL || service->initialized != 1U || registry == NULL)
        return DAK_DESKTOP_STATUS_INVALID_ARGUMENT;
    memset(&provider, 0, sizeof(provider));
    provider.abi_version = DAK_DESKTOP_SERVICE_ABI_VERSION;
    provider.struct_size = (uint32_t)sizeof(provider);
    provider.service_id = DAK_DESKTOP_SERVICE_DEVICES;
    provider.max_payload_bytes = (uint32_t)sizeof(dak_input_event);
    provider.supported_capabilities = DAK_DESKTOP_CAP_DEVICE_READ;
    provider.context = service;
    provider.dispatch = dak_input_service_provider_dispatch;
    return dak_desktop_provider_register(registry, &provider);
}

const char *dak_input_service_status_name(dak_input_service_status status)
{
    switch (status) {
    case DAK_INPUT_SERVICE_OK: return "ok";
    case DAK_INPUT_SERVICE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_INPUT_SERVICE_CAPACITY: return "capacity";
    case DAK_INPUT_SERVICE_NOT_FOUND: return "not-found";
    case DAK_INPUT_SERVICE_DUPLICATE: return "duplicate-device";
    case DAK_INPUT_SERVICE_ACCESS_DENIED: return "access-denied";
    case DAK_INPUT_SERVICE_NO_FOCUS: return "no-focused-session";
    case DAK_INPUT_SERVICE_QUEUE_FULL: return "queue-full";
    case DAK_INPUT_SERVICE_QUEUE_EMPTY: return "queue-empty";
    case DAK_INPUT_SERVICE_BAD_DEVICE: return "unknown-device";
    default: return "unknown";
    }
}
