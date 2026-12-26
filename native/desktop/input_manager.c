#include "dak/desktop/input_manager.h"

#include <string.h>

static dak_input_device_record *find_device(dak_input_manager *manager,
                                             uint32_t device_id)
{
    if (manager == NULL || device_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_INPUT_MANAGER_MAX_DEVICES; ++i) {
        dak_input_device_record *device = &manager->devices[i];
        if (device->attached && device->device_id == device_id) return device;
    }
    return NULL;
}

static bool event_matches_device(const dak_input_device_record *device,
                                 const dak_input_event *event)
{
    if (device == NULL || event == NULL) return false;
    switch (device->kind) {
        case DAK_INPUT_DEVICE_KEYBOARD:
            return event->type == DAK_INPUT_KEY;
        case DAK_INPUT_DEVICE_POINTER:
            return event->type == DAK_INPUT_POINTER_MOTION ||
                event->type == DAK_INPUT_POINTER_BUTTON ||
                event->type == DAK_INPUT_SCROLL;
        case DAK_INPUT_DEVICE_TOUCHSCREEN:
            return event->type == DAK_INPUT_TOUCH;
        case DAK_INPUT_DEVICE_GAMEPAD:
            return event->type == DAK_INPUT_GAMEPAD_BUTTON ||
                event->type == DAK_INPUT_GAMEPAD_AXIS;
        default:
            return false;
    }
}

dak_input_manager_status dak_input_manager_init(dak_input_manager *manager)
{
    if (manager == NULL) return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    (void)memset(manager, 0, sizeof(*manager));
    if (dak_input_queue_init(&manager->queue, manager->queue_storage,
                             DAK_DESKTOP_INPUT_QUEUE_MAX) != DAK_INPUT_OK) {
        return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    }
    manager->generation = 1u;
    manager->focused_process = 0u;
    manager->initialized = true;
    return DAK_INPUT_MANAGER_OK;
}

dak_input_manager_status dak_input_manager_register_device(
    dak_input_manager *manager,
    uint32_t registrar_process,
    uint32_t device_id,
    uint32_t owner_service_process,
    dak_input_device_kind kind
)
{
    dak_input_device_record *slot = NULL;
    if (manager == NULL || !manager->initialized || registrar_process == 0u ||
        device_id == 0u || owner_service_process == 0u ||
        kind < DAK_INPUT_DEVICE_KEYBOARD || kind > DAK_INPUT_DEVICE_GAMEPAD) {
        return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    }
    if (registrar_process != DAK_INPUT_MANAGER_SYSTEM_PROCESS) {
        return DAK_INPUT_MANAGER_PERMISSION_DENIED;
    }
    if (find_device(manager, device_id) != NULL) return DAK_INPUT_MANAGER_DEVICE_EXISTS;
    if (manager->device_count >= DAK_INPUT_MANAGER_MAX_DEVICES) {
        return DAK_INPUT_MANAGER_CAPACITY;
    }
    if (manager->generation == UINT32_MAX) return DAK_INPUT_MANAGER_OVERFLOW;
    for (size_t i = 0u; i < DAK_INPUT_MANAGER_MAX_DEVICES; ++i) {
        if (!manager->devices[i].attached) {
            slot = &manager->devices[i];
            break;
        }
    }
    if (slot == NULL) return DAK_INPUT_MANAGER_CAPACITY;
    (void)memset(slot, 0, sizeof(*slot));
    slot->device_id = device_id;
    slot->owner_service_process = owner_service_process;
    slot->generation = manager->generation++;
    slot->kind = kind;
    slot->attached = true;
    ++manager->device_count;
    return DAK_INPUT_MANAGER_OK;
}

dak_input_manager_status dak_input_manager_unregister_device(
    dak_input_manager *manager,
    uint32_t caller_process,
    uint32_t device_id
)
{
    dak_input_device_record *device;
    if (manager == NULL || !manager->initialized || caller_process == 0u ||
        device_id == 0u) return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    device = find_device(manager, device_id);
    if (device == NULL) return DAK_INPUT_MANAGER_DEVICE_NOT_FOUND;
    if (caller_process != DAK_INPUT_MANAGER_SYSTEM_PROCESS &&
        caller_process != device->owner_service_process) {
        return DAK_INPUT_MANAGER_PERMISSION_DENIED;
    }
    (void)memset(device, 0, sizeof(*device));
    --manager->device_count;
    return DAK_INPUT_MANAGER_OK;
}

dak_input_manager_status dak_input_manager_set_focus(
    dak_input_manager *manager,
    uint32_t compositor_process,
    uint32_t focused_process
)
{
    if (manager == NULL || !manager->initialized ||
        compositor_process == 0u || focused_process == 0u) {
        return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    }
    if (compositor_process != DAK_INPUT_MANAGER_SYSTEM_PROCESS) {
        return DAK_INPUT_MANAGER_PERMISSION_DENIED;
    }
    manager->focused_process = focused_process;
    return DAK_INPUT_MANAGER_OK;
}

dak_input_manager_status dak_input_manager_publish(
    dak_input_manager *manager,
    uint32_t owner_service_process,
    const dak_input_event *event
)
{
    dak_input_device_record *device;
    dak_input_status status;
    if (manager == NULL || !manager->initialized ||
        owner_service_process == 0u || event == NULL) {
        return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    }
    device = find_device(manager, event->device_id);
    if (device == NULL) return DAK_INPUT_MANAGER_STALE_DEVICE;
    if (device->owner_service_process != owner_service_process) {
        return DAK_INPUT_MANAGER_PERMISSION_DENIED;
    }
    if (!event_matches_device(device, event)) return DAK_INPUT_MANAGER_INVALID_EVENT;
    status = dak_input_queue_push(&manager->queue, event);
    switch (status) {
        case DAK_INPUT_OK: return DAK_INPUT_MANAGER_OK;
        case DAK_INPUT_QUEUE_FULL: return DAK_INPUT_MANAGER_QUEUE_FULL;
        case DAK_INPUT_INVALID_EVENT: return DAK_INPUT_MANAGER_INVALID_EVENT;
        case DAK_INPUT_SEQUENCE_EXHAUSTED: return DAK_INPUT_MANAGER_OVERFLOW;
        default: return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    }
}

dak_input_manager_status dak_input_manager_read(
    dak_input_manager *manager,
    uint32_t caller_process,
    dak_input_event *event
)
{
    dak_input_event candidate;
    uint32_t attempts;
    if (manager == NULL || !manager->initialized ||
        caller_process == 0u || event == NULL) {
        return DAK_INPUT_MANAGER_INVALID_ARGUMENT;
    }
    if (manager->focused_process == 0u ||
        manager->focused_process != caller_process) {
        return DAK_INPUT_MANAGER_PERMISSION_DENIED;
    }
    attempts = dak_input_queue_count(&manager->queue);
    while (attempts != 0u) {
        --attempts;
        if (dak_input_queue_pop(&manager->queue, &candidate) != DAK_INPUT_OK) {
            return DAK_INPUT_MANAGER_QUEUE_EMPTY;
        }
        if (find_device(manager, candidate.device_id) == NULL) {
            continue; /* device was unplugged after the event was queued */
        }
        *event = candidate;
        return DAK_INPUT_MANAGER_OK;
    }
    return DAK_INPUT_MANAGER_QUEUE_EMPTY;
}

const char *dak_input_manager_status_name(dak_input_manager_status status)
{
    switch (status) {
        case DAK_INPUT_MANAGER_OK: return "ok";
        case DAK_INPUT_MANAGER_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_INPUT_MANAGER_PERMISSION_DENIED: return "permission-denied";
        case DAK_INPUT_MANAGER_DEVICE_NOT_FOUND: return "device-not-found";
        case DAK_INPUT_MANAGER_DEVICE_EXISTS: return "device-exists";
        case DAK_INPUT_MANAGER_CAPACITY: return "capacity";
        case DAK_INPUT_MANAGER_QUEUE_FULL: return "queue-full";
        case DAK_INPUT_MANAGER_QUEUE_EMPTY: return "queue-empty";
        case DAK_INPUT_MANAGER_INVALID_EVENT: return "invalid-event";
        case DAK_INPUT_MANAGER_STALE_DEVICE: return "stale-device";
        case DAK_INPUT_MANAGER_OVERFLOW: return "overflow";
        default: return "unknown";
    }
}
