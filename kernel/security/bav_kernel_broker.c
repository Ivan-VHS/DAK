#include "bav_kernel_broker.h"

static void broker_lock(dak_bav_kernel_broker *broker)
{
    while (atomic_flag_test_and_set_explicit(&broker->lock, memory_order_acquire)) {
        /* Bounded table; no allocation is performed while holding the lock. */
    }
}

static void broker_unlock(dak_bav_kernel_broker *broker)
{
    atomic_flag_clear_explicit(&broker->lock, memory_order_release);
}

static int principal_valid(dak_capability_principal principal)
{
    return principal.id != 0u && principal.generation != 0u;
}

static int principal_equal(dak_capability_principal left,
                           dak_capability_principal right)
{
    return left.id == right.id && left.generation == right.generation;
}

static dak_bav_broker_status map_control_status(
    dak_net_firewall_control_status status)
{
    if (status == DAK_NET_FIREWALL_CONTROL_OK) return DAK_BAV_BROKER_OK;
    if (status == DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED)
        return DAK_BAV_BROKER_UNAUTHORIZED;
    if (status == DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE)
        return DAK_BAV_BROKER_LEDGER_FAILURE;
    return DAK_BAV_BROKER_INVALID_ARGUMENT;
}

static dak_bav_broker_entry *find_entry(
    dak_bav_kernel_broker *broker,
    dak_bav_process_handle handle,
    dak_capability_principal caller)
{
    dak_bav_broker_entry *entry;
    if (handle.slot >= DAK_BAV_KERNEL_BROKER_MAX_PROCESSES ||
        handle.generation == 0u || !principal_valid(caller))
        return NULL;
    entry = &broker->entries[handle.slot];
    if (entry->active == 0u || entry->generation != handle.generation ||
        entry->owner.id != handle.owner_id ||
        entry->owner.generation != handle.owner_generation ||
        !principal_equal(entry->owner, caller))
        return NULL;
    return entry;
}

dak_bav_broker_status dak_bav_broker_init(
    dak_bav_kernel_broker *broker,
    dak_capability_ledger *ledger,
    dak_capability_principal kernel_authority,
    uint64_t monotonic_now)
{
    dak_net_firewall_control_status status;
    if (broker == NULL || ledger == NULL || !principal_valid(kernel_authority))
        return DAK_BAV_BROKER_INVALID_ARGUMENT;
    broker->ledger = ledger;
    broker->authority = kernel_authority;
    broker->initialized = 0u;
    broker->reserved = 0u;
    atomic_flag_clear_explicit(&broker->lock, memory_order_release);
    for (size_t index = 0u; index < DAK_BAV_KERNEL_BROKER_MAX_PROCESSES; ++index) {
        broker->entries[index].owner.id = 0u;
        broker->entries[index].owner.generation = 0u;
        broker->entries[index].capability.slot = DAK_CAPABILITY_INVALID_SLOT;
        broker->entries[index].capability.reserved = 0u;
        broker->entries[index].capability.generation = 0u;
        broker->entries[index].capability.epoch = 0u;
        broker->entries[index].generation = 1u;
        broker->entries[index].active = 0u;
    }
    status = dak_net_firewall_system_control_init(
        ledger, kernel_authority, monotonic_now);
    if (status != DAK_NET_FIREWALL_CONTROL_OK)
        return map_control_status(status);
    broker->initialized = 1u;
    return DAK_BAV_BROKER_OK;
}

dak_bav_broker_status dak_bav_broker_bind_process(
    dak_bav_kernel_broker *broker,
    dak_capability_principal authenticated_process,
    uint64_t operation_quota,
    uint64_t expires_at,
    uint64_t monotonic_now,
    dak_bav_process_handle *out_handle)
{
    dak_bav_process_handle result = {0};
    dak_net_firewall_control_status status;
    dak_capability_handle capability = {0};
    dak_net_firewall *firewall;
    dak_bav_broker_entry *entry = NULL;
    size_t slot = DAK_BAV_KERNEL_BROKER_MAX_PROCESSES;

    if (out_handle != NULL) {
        out_handle->slot = DAK_CAPABILITY_INVALID_SLOT;
        out_handle->generation = 0u;
        out_handle->owner_id = 0u;
        out_handle->owner_generation = 0u;
    }
    if (broker == NULL || broker->initialized == 0u || out_handle == NULL ||
        !principal_valid(authenticated_process) || operation_quota == 0u ||
        expires_at <= monotonic_now)
        return DAK_BAV_BROKER_INVALID_ARGUMENT;

    broker_lock(broker);
    for (size_t index = 0u; index < DAK_BAV_KERNEL_BROKER_MAX_PROCESSES; ++index) {
        if (broker->entries[index].active != 0u &&
            principal_equal(broker->entries[index].owner, authenticated_process)) {
            broker_unlock(broker);
            return DAK_BAV_BROKER_UNAUTHORIZED;
        }
        if (slot == DAK_BAV_KERNEL_BROKER_MAX_PROCESSES &&
            broker->entries[index].active == 0u)
            slot = index;
    }
    if (slot == DAK_BAV_KERNEL_BROKER_MAX_PROCESSES) {
        broker_unlock(broker);
        return DAK_BAV_BROKER_CAPACITY;
    }
    entry = &broker->entries[slot];
    status = dak_net_firewall_system_delegate_control(
        authenticated_process, operation_quota, expires_at, monotonic_now,
        &capability);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) {
        broker_unlock(broker);
        return map_control_status(status);
    }
    firewall = dak_net_firewall_system_get();
    status = dak_net_firewall_control_init(
        &entry->control, firewall, broker->ledger, capability,
        authenticated_process, DAK_NET_FIREWALL_SYSTEM_OBJECT_ID,
        DAK_NET_FIREWALL_SYSTEM_OBJECT_GENERATION);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) {
        uint32_t revoked_count = 0u;
        (void)dak_capability_revoke_as_authority(
            broker->ledger, broker->authority, capability, monotonic_now,
            &revoked_count);
        broker_unlock(broker);
        return map_control_status(status);
    }
    entry->owner = authenticated_process;
    entry->capability = capability;
    if (entry->generation == 0u) entry->generation = 1u;
    entry->active = 1u;
    result.slot = (uint32_t)slot;
    result.generation = entry->generation;
    result.owner_id = authenticated_process.id;
    result.owner_generation = authenticated_process.generation;
    *out_handle = result;
    broker_unlock(broker);
    return DAK_BAV_BROKER_OK;
}

dak_bav_broker_status dak_bav_broker_add_firewall_rule(
    dak_bav_kernel_broker *broker,
    dak_bav_process_handle process_handle,
    dak_capability_principal authenticated_caller,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t monotonic_now)
{
    dak_bav_broker_entry *entry;
    dak_net_firewall_control_status status;
    if (broker == NULL || broker->initialized == 0u || rule == NULL)
        return DAK_BAV_BROKER_INVALID_ARGUMENT;
    broker_lock(broker);
    entry = find_entry(broker, process_handle, authenticated_caller);
    if (entry == NULL) {
        broker_unlock(broker);
        return DAK_BAV_BROKER_UNAUTHORIZED;
    }
    status = dak_net_firewall_control_add(&entry->control, rule, monotonic_now);
    broker_unlock(broker);
    return map_control_status(status);
}

dak_bav_broker_status dak_bav_broker_remove_firewall_rule(
    dak_bav_kernel_broker *broker,
    dak_bav_process_handle process_handle,
    dak_capability_principal authenticated_caller,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t monotonic_now)
{
    dak_bav_broker_entry *entry;
    dak_net_firewall_control_status status;
    if (broker == NULL || broker->initialized == 0u || rule == NULL)
        return DAK_BAV_BROKER_INVALID_ARGUMENT;
    broker_lock(broker);
    entry = find_entry(broker, process_handle, authenticated_caller);
    if (entry == NULL) {
        broker_unlock(broker);
        return DAK_BAV_BROKER_UNAUTHORIZED;
    }
    status = dak_net_firewall_control_remove(&entry->control, rule, monotonic_now);
    broker_unlock(broker);
    return map_control_status(status);
}

dak_bav_broker_status dak_bav_broker_revoke_process(
    dak_bav_kernel_broker *broker,
    dak_capability_principal authenticated_process,
    uint64_t monotonic_now)
{
    if (broker == NULL || broker->initialized == 0u ||
        !principal_valid(authenticated_process))
        return DAK_BAV_BROKER_INVALID_ARGUMENT;
    broker_lock(broker);
    for (size_t index = 0u; index < DAK_BAV_KERNEL_BROKER_MAX_PROCESSES; ++index) {
        dak_bav_broker_entry *entry = &broker->entries[index];
        if (entry->active == 0u ||
            !principal_equal(entry->owner, authenticated_process)) continue;
        uint32_t revoked_count = 0u;
        const dak_capability_status revoked = dak_capability_revoke_as_authority(
            broker->ledger, broker->authority, entry->capability,
            monotonic_now, &revoked_count);
        if (revoked != DAK_CAPABILITY_OK) {
            broker_unlock(broker);
            return DAK_BAV_BROKER_LEDGER_FAILURE;
        }
        entry->active = 0u;
        entry->owner.id = 0u;
        entry->owner.generation = 0u;
        entry->capability.slot = DAK_CAPABILITY_INVALID_SLOT;
        entry->capability.generation = 0u;
        entry->capability.epoch = 0u;
        entry->control.firewall = NULL;
        entry->control.ledger = NULL;
        ++entry->generation;
        if (entry->generation == 0u) entry->generation = 1u;
        broker_unlock(broker);
        return DAK_BAV_BROKER_OK;
    }
    broker_unlock(broker);
    return DAK_BAV_BROKER_STALE_HANDLE;
}

const char *dak_bav_broker_status_name(dak_bav_broker_status status)
{
    switch (status) {
    case DAK_BAV_BROKER_OK: return "ok";
    case DAK_BAV_BROKER_INVALID_ARGUMENT: return "invalid argument";
    case DAK_BAV_BROKER_NOT_READY: return "not ready";
    case DAK_BAV_BROKER_CAPACITY: return "capacity";
    case DAK_BAV_BROKER_UNAUTHORIZED: return "unauthorized";
    case DAK_BAV_BROKER_STALE_HANDLE: return "stale handle";
    case DAK_BAV_BROKER_LEDGER_FAILURE: return "ledger failure";
    default: return "unknown BAV broker status";
    }
}
