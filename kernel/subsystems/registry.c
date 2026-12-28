#include "registry.h"

static int valid_id(uint16_t subsystem_id) {
    return subsystem_id >= 1u &&
           subsystem_id <= DAK_KERNEL_SUBSYSTEM_COUNT;
}

static int valid_state(dak_kernel_subsystem_state state) {
    return state >= DAK_KERNEL_SUBSYSTEM_DECLARED &&
           state <= DAK_KERNEL_SUBSYSTEM_FAILED;
}

static int transition_allowed(
    dak_kernel_subsystem_state current,
    dak_kernel_subsystem_state next
) {
    if (current == next) return 1;

    switch (current) {
        case DAK_KERNEL_SUBSYSTEM_DECLARED:
            return next == DAK_KERNEL_SUBSYSTEM_STARTING;
        case DAK_KERNEL_SUBSYSTEM_STARTING:
            return next == DAK_KERNEL_SUBSYSTEM_READY ||
                   next == DAK_KERNEL_SUBSYSTEM_DEGRADED ||
                   next == DAK_KERNEL_SUBSYSTEM_FAILED;
        case DAK_KERNEL_SUBSYSTEM_READY:
            return next == DAK_KERNEL_SUBSYSTEM_DEGRADED ||
                   next == DAK_KERNEL_SUBSYSTEM_FAILED;
        case DAK_KERNEL_SUBSYSTEM_DEGRADED:
            return next == DAK_KERNEL_SUBSYSTEM_READY ||
                   next == DAK_KERNEL_SUBSYSTEM_STARTING ||
                   next == DAK_KERNEL_SUBSYSTEM_FAILED;
        case DAK_KERNEL_SUBSYSTEM_FAILED:
            return next == DAK_KERNEL_SUBSYSTEM_STARTING;
        default:
            return 0;
    }
}

void dak_kernel_subsystem_registry_init(
    dak_kernel_subsystem_registry *registry
) {
    if (registry == NULL) return;
    for (size_t index = 0u; index < DAK_KERNEL_SUBSYSTEM_COUNT; ++index) {
        registry->states[index] = (uint8_t)DAK_KERNEL_SUBSYSTEM_DECLARED;
    }
}

dak_kernel_subsystem_status dak_kernel_subsystem_registry_transition(
    dak_kernel_subsystem_registry *registry,
    uint16_t subsystem_id,
    dak_kernel_subsystem_state next_state
) {
    dak_kernel_subsystem_state current;

    if (registry == NULL) return DAK_KERNEL_SUBSYSTEM_INVALID_ARGUMENT;
    if (!valid_id(subsystem_id)) return DAK_KERNEL_SUBSYSTEM_INVALID_ID;
    if (!valid_state(next_state)) return DAK_KERNEL_SUBSYSTEM_INVALID_STATE;

    current = (dak_kernel_subsystem_state)registry->states[subsystem_id - 1u];
    if (!valid_state(current)) return DAK_KERNEL_SUBSYSTEM_INVALID_STATE;
    if (!transition_allowed(current, next_state))
        return DAK_KERNEL_SUBSYSTEM_INVALID_TRANSITION;

    registry->states[subsystem_id - 1u] = (uint8_t)next_state;
    return DAK_KERNEL_SUBSYSTEM_OK;
}

dak_kernel_subsystem_status dak_kernel_subsystem_registry_get(
    const dak_kernel_subsystem_registry *registry,
    uint16_t subsystem_id,
    dak_kernel_subsystem_state *state
) {
    if (registry == NULL || state == NULL)
        return DAK_KERNEL_SUBSYSTEM_INVALID_ARGUMENT;
    if (!valid_id(subsystem_id)) return DAK_KERNEL_SUBSYSTEM_INVALID_ID;

    *state = (dak_kernel_subsystem_state)registry->states[subsystem_id - 1u];
    if (!valid_state(*state)) return DAK_KERNEL_SUBSYSTEM_INVALID_STATE;
    return DAK_KERNEL_SUBSYSTEM_OK;
}

size_t dak_kernel_subsystem_registry_count(
    const dak_kernel_subsystem_registry *registry,
    dak_kernel_subsystem_state state
) {
    size_t count = 0u;
    size_t index;

    if (registry == NULL || !valid_state(state)) return 0u;
    for (index = 0u; index < DAK_KERNEL_SUBSYSTEM_COUNT; ++index) {
        if (registry->states[index] == (uint8_t)state) ++count;
    }
    return count;
}
