#include "effect_policy.h"

static const dak_effect_requirement REQUIREMENTS[] = {
    { "console.read", DAK_RESOURCE_EVENT_STREAM, DAK_CAP_READ },
    { "console.write", DAK_RESOURCE_EVENT_STREAM, DAK_CAP_WRITE },
    { "filesystem.read", DAK_RESOURCE_STORAGE, DAK_CAP_READ },
    { "filesystem.write", DAK_RESOURCE_STORAGE, DAK_CAP_WRITE },
    { "filesystem.metadata", DAK_RESOURCE_STORAGE, DAK_CAP_OBSERVE },
    { "network.receive", DAK_RESOURCE_NETWORK, DAK_CAP_READ },
    { "network.send", DAK_RESOURCE_NETWORK, DAK_CAP_WRITE },
    { "clock.read", DAK_RESOURCE_EVENT_STREAM, DAK_CAP_OBSERVE },
    { "process.spawn", DAK_RESOURCE_PROCESS, DAK_CAP_EXECUTE },
    { "native.invoke", DAK_RESOURCE_PROCESS, DAK_CAP_EXECUTE },
    { "device.read", DAK_RESOURCE_DEVICE, DAK_CAP_READ },
    { "device.write", DAK_RESOURCE_DEVICE, DAK_CAP_WRITE },
    { "memory.allocate", DAK_RESOURCE_MEMORY, DAK_CAP_WRITE },
    { "memory.release", DAK_RESOURCE_MEMORY, DAK_CAP_MANAGE },
    { "synchronize", DAK_RESOURCE_EVENT_STREAM, DAK_CAP_CONTROL },
    { "unsafe.control", DAK_RESOURCE_DEVICE, DAK_CAP_CONTROL | DAK_CAP_MANAGE }
};

dak_capability_status dak_effect_requirement_for(
    dak_effect_operation operation,
    dak_effect_requirement *out_requirement
) {
    const size_t count = sizeof(REQUIREMENTS) / sizeof(REQUIREMENTS[0]);
    if (out_requirement == 0 || operation < DAK_EFFECT_CONSOLE_READ ||
        (size_t)operation > count) return DAK_CAPABILITY_INVALID_ARGUMENT;
    *out_requirement = REQUIREMENTS[(size_t)operation - 1u];
    return DAK_CAPABILITY_OK;
}

dak_capability_status dak_effect_reserve(
    dak_capability_ledger *ledger,
    dak_capability_handle capability,
    dak_capability_principal caller,
    dak_effect_operation operation,
    uint64_t object_id,
    uint64_t object_generation,
    uint64_t range_begin,
    uint64_t range_bytes,
    uint64_t sequence,
    uint64_t now,
    dak_capability_ticket *out_ticket
) {
    dak_effect_requirement requirement;
    dak_capability_status status = dak_effect_requirement_for(operation, &requirement);
    if (status != DAK_CAPABILITY_OK) return status;
    return dak_capability_reserve(
        ledger, capability, caller, requirement.required_rights,
        requirement.resource_type, object_id, object_generation,
        range_begin, range_bytes, sequence, now, out_ticket
    );
}

dak_capability_status dak_effect_commit(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller,
    uint64_t actual_bytes
) {
    return dak_capability_commit(ledger, ticket, caller, actual_bytes);
}

dak_capability_status dak_effect_abort(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller
) {
    return dak_capability_abort(ledger, ticket, caller);
}
