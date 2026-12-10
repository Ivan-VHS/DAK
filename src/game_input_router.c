#include "dak/game/input_router.h"

#include <limits.h>
#include <string.h>

static int router_valid(const DakGameInputRouter *router) {
    return router != NULL && router->initialized == 1u &&
           router->devices != NULL && router->bindings != NULL &&
           router->events != NULL && router->device_capacity > 0u &&
           router->binding_capacity > 0u && router->event_capacity > 0u &&
           router->event_head < router->event_capacity &&
           router->event_count <= router->event_capacity &&
           router->binding_count <= router->binding_capacity;
}

static DakGameInputDeviceSlot *resolve_device(
    DakGameInputRouter *router,
    DakGameInputDeviceHandle handle
) {
    DakGameInputDeviceSlot *slot;
    if (!router_valid(router) || handle.index >= router->device_capacity ||
        handle.generation == 0u) return NULL;
    slot = &router->devices[handle.index];
    if (slot->active != 1u || slot->generation != handle.generation) return NULL;
    return slot;
}

static int16_t normalize_axis(int32_t value, int16_t deadzone, int16_t scale) {
    int32_t magnitude = value < 0 ? -value : value;
    int32_t normalized;
    int32_t scaled;
    if (magnitude <= (int32_t)deadzone) return 0;
    normalized = ((magnitude - (int32_t)deadzone) * 32767) /
                 (32767 - (int32_t)deadzone);
    scaled = (normalized * (int32_t)scale) / 32767;
    if (scaled > 32767) scaled = 32767;
    return (int16_t)(value < 0 ? -scaled : scaled);
}

DakGameInputStatus dak_game_input_router_init(
    DakGameInputRouter *router,
    DakGameInputDeviceSlot *devices,
    uint32_t device_capacity,
    DakGameInputBinding *bindings,
    uint32_t binding_capacity,
    DakGameActionEvent *events,
    size_t event_capacity
) {
    if (router == NULL || devices == NULL || bindings == NULL || events == NULL ||
        device_capacity == 0u || device_capacity > DAK_GAME_INPUT_MAX_DEVICES ||
        binding_capacity == 0u || binding_capacity > DAK_GAME_INPUT_MAX_BINDINGS ||
        event_capacity == 0u || event_capacity > 1048576u) {
        return DAK_GAME_INPUT_INVALID_ARGUMENT;
    }
    memset(devices, 0, (size_t)device_capacity * sizeof(*devices));
    memset(bindings, 0, (size_t)binding_capacity * sizeof(*bindings));
    memset(events, 0, event_capacity * sizeof(*events));
    memset(router, 0, sizeof(*router));
    router->devices = devices;
    router->bindings = bindings;
    router->events = events;
    router->device_capacity = device_capacity;
    router->binding_capacity = binding_capacity;
    router->event_capacity = event_capacity;
    router->initialized = 1u;
    return DAK_GAME_INPUT_OK;
}

DakGameInputStatus dak_game_input_device_connect(
    DakGameInputRouter *router,
    uint64_t provider_device_id,
    uint32_t controller_profile_id,
    DakGameInputDeviceHandle *handle_out
) {
    uint32_t index;
    if (!router_valid(router) || provider_device_id == 0u ||
        controller_profile_id == 0u || handle_out == NULL) {
        return DAK_GAME_INPUT_INVALID_ARGUMENT;
    }
    for (index = 0u; index < router->device_capacity; ++index) {
        const DakGameInputDeviceSlot *slot = &router->devices[index];
        if (slot->active == 1u && slot->provider_device_id == provider_device_id) {
            return DAK_GAME_INPUT_DUPLICATE_DEVICE;
        }
    }
    for (index = 0u; index < router->device_capacity; ++index) {
        DakGameInputDeviceSlot *slot = &router->devices[index];
        if (slot->active == 0u && slot->retired == 0u) {
            if (slot->generation == 0u) slot->generation = 1u;
            slot->active = 1u;
            slot->provider_device_id = provider_device_id;
            slot->controller_profile_id = controller_profile_id;
            slot->last_timestamp_ns = 0u;
            slot->timestamp_initialized = 0u;
            handle_out->index = index;
            handle_out->generation = slot->generation;
            return DAK_GAME_INPUT_OK;
        }
    }
    return DAK_GAME_INPUT_CAPACITY_EXCEEDED;
}

DakGameInputStatus dak_game_input_device_disconnect(
    DakGameInputRouter *router,
    DakGameInputDeviceHandle handle
) {
    DakGameInputDeviceSlot *slot = resolve_device(router, handle);
    if (slot == NULL) return DAK_GAME_INPUT_STALE_DEVICE;
    slot->active = 0u;
    slot->provider_device_id = 0u;
    slot->controller_profile_id = 0u;
    slot->last_timestamp_ns = 0u;
    slot->timestamp_initialized = 0u;
    if (slot->generation == UINT32_MAX) {
        slot->retired = 1u;
    } else {
        ++slot->generation;
    }
    return DAK_GAME_INPUT_OK;
}

DakGameInputStatus dak_game_input_bind(
    DakGameInputRouter *router,
    const DakGameInputBinding *binding
) {
    uint32_t index;
    if (!router_valid(router) || binding == NULL ||
        binding->controller_profile_id == 0u || binding->action_id == 0u ||
        (binding->kind != DAK_GAME_INPUT_BUTTON &&
         binding->kind != DAK_GAME_INPUT_AXIS) ||
        binding->deadzone_q15 < 0 || binding->deadzone_q15 >= 32767 ||
        binding->scale_q15 <= 0 || binding->scale_q15 > 32767 ||
        (binding->kind == DAK_GAME_INPUT_BUTTON &&
         (binding->deadzone_q15 != 0 || binding->scale_q15 != 32767))) {
        return DAK_GAME_INPUT_INVALID_ARGUMENT;
    }
    for (index = 0u; index < router->binding_count; ++index) {
        const DakGameInputBinding *existing = &router->bindings[index];
        if (existing->controller_profile_id == binding->controller_profile_id &&
            existing->input_code == binding->input_code &&
            existing->kind == binding->kind &&
            existing->action_id == binding->action_id) {
            return DAK_GAME_INPUT_INVALID_ARGUMENT;
        }
    }
    if (router->binding_count >= router->binding_capacity) {
        return DAK_GAME_INPUT_CAPACITY_EXCEEDED;
    }
    router->bindings[router->binding_count++] = *binding;
    return DAK_GAME_INPUT_OK;
}

DakGameInputStatus dak_game_input_route(
    DakGameInputRouter *router,
    DakGameInputDeviceHandle device,
    uint32_t kind,
    uint32_t input_code,
    int32_t value,
    uint64_t timestamp_ns
) {
    DakGameInputDeviceSlot *slot = resolve_device(router, device);
    uint32_t index;
    size_t matches = 0u;
    if (slot == NULL) return DAK_GAME_INPUT_STALE_DEVICE;
    if ((kind != DAK_GAME_INPUT_BUTTON && kind != DAK_GAME_INPUT_AXIS) ||
        (kind == DAK_GAME_INPUT_BUTTON && value != 0 && value != 1) ||
        (kind == DAK_GAME_INPUT_AXIS && (value < -32767 || value > 32767))) {
        return DAK_GAME_INPUT_INVALID_ARGUMENT;
    }
    if (slot->timestamp_initialized == 1u &&
        timestamp_ns < slot->last_timestamp_ns) {
        return DAK_GAME_INPUT_TIMESTAMP_REGRESSION;
    }
    for (index = 0u; index < router->binding_count; ++index) {
        const DakGameInputBinding *binding = &router->bindings[index];
        if (binding->controller_profile_id == slot->controller_profile_id &&
            binding->input_code == input_code && binding->kind == kind) {
            ++matches;
        }
    }
    if (matches == 0u) return DAK_GAME_INPUT_UNMAPPED;
    if (matches > router->event_capacity - router->event_count) {
        return DAK_GAME_INPUT_BACKPRESSURE;
    }
    if (matches > UINT64_MAX - router->next_sequence) {
        return DAK_GAME_INPUT_SEQUENCE_EXHAUSTED;
    }

    for (index = 0u; index < router->binding_count; ++index) {
        const DakGameInputBinding *binding = &router->bindings[index];
        DakGameActionEvent event;
        size_t tail;
        if (binding->controller_profile_id != slot->controller_profile_id ||
            binding->input_code != input_code || binding->kind != kind) {
            continue;
        }
        memset(&event, 0, sizeof(event));
        event.sequence = ++router->next_sequence;
        event.timestamp_ns = timestamp_ns;
        event.device = device;
        event.action_id = binding->action_id;
        event.kind = kind;
        event.value_q15 = kind == DAK_GAME_INPUT_BUTTON
            ? (int16_t)(value != 0 ? 32767 : 0)
            : normalize_axis(value, binding->deadzone_q15, binding->scale_q15);
        tail = (router->event_head + router->event_count) % router->event_capacity;
        router->events[tail] = event;
        ++router->event_count;
    }
    slot->last_timestamp_ns = timestamp_ns;
    slot->timestamp_initialized = 1u;
    return DAK_GAME_INPUT_OK;
}

DakGameInputStatus dak_game_input_pop(
    DakGameInputRouter *router,
    DakGameActionEvent *event_out
) {
    if (!router_valid(router) || event_out == NULL) {
        return DAK_GAME_INPUT_INVALID_ARGUMENT;
    }
    if (router->event_count == 0u) return DAK_GAME_INPUT_QUEUE_EMPTY;
    *event_out = router->events[router->event_head];
    memset(&router->events[router->event_head], 0,
           sizeof(router->events[router->event_head]));
    router->event_head = (router->event_head + 1u) % router->event_capacity;
    --router->event_count;
    return DAK_GAME_INPUT_OK;
}

const char *dak_game_input_status_name(DakGameInputStatus status) {
    switch (status) {
    case DAK_GAME_INPUT_OK: return "ok";
    case DAK_GAME_INPUT_INVALID_ARGUMENT: return "invalid input route argument";
    case DAK_GAME_INPUT_CAPACITY_EXCEEDED: return "input router capacity exceeded";
    case DAK_GAME_INPUT_STALE_DEVICE: return "stale input device handle";
    case DAK_GAME_INPUT_DUPLICATE_DEVICE: return "provider device already connected";
    case DAK_GAME_INPUT_QUEUE_EMPTY: return "input action queue is empty";
    case DAK_GAME_INPUT_BACKPRESSURE: return "input action queue backpressure";
    case DAK_GAME_INPUT_SEQUENCE_EXHAUSTED: return "input action sequence exhausted";
    case DAK_GAME_INPUT_TIMESTAMP_REGRESSION: return "input provider timestamp regressed";
    case DAK_GAME_INPUT_UNMAPPED: return "input code has no matching controller binding";
    default: return "unknown input router status";
    }
}
