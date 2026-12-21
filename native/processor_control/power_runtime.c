#include "dak/power_runtime.h"

static void zero_memory(void *memory, size_t size) {
    unsigned char *bytes = (unsigned char *)memory;
    for (size_t i = 0U; i < size; ++i) bytes[i] = 0U;
}

static int runtime_valid(const DakProcessorPowerRuntime *runtime) {
    return runtime != NULL &&
           runtime->magic == DAK_PROCESSOR_POWER_RUNTIME_MAGIC &&
           runtime->logical_cpu_count != 0U &&
           runtime->logical_cpu_count <= DAK_PROCESSOR_MAX_LOGICAL_CPUS &&
           runtime->topology_generation != 0U &&
           runtime->automatic_apply_enabled <= 1U &&
           (unsigned)runtime->active_profile <=
               (unsigned)DAK_PROCESSOR_POWER_THERMAL_GUARD &&
           runtime->adapter_count <= DAK_PROCESSOR_POWER_MAX_ADAPTERS;
}

static int adapter_kind_valid(DakProcessorPowerAdapterKind kind) {
    return kind == DAK_POWER_ADAPTER_FREQUENCY ||
           kind == DAK_POWER_ADAPTER_THERMAL;
}

static size_t find_adapter(
    const DakProcessorPowerRuntime *runtime,
    uint32_t adapter_id
) {
    for (size_t i = 0U; i < runtime->adapter_count; ++i) {
        if (runtime->adapters[i].adapter_id == adapter_id) return i;
    }
    return DAK_PROCESSOR_POWER_MAX_ADAPTERS;
}

DakProcessorStatus dak_processor_power_runtime_init(
    DakProcessorPowerRuntime *runtime,
    uint32_t logical_cpu_count,
    uint32_t topology_generation
) {
    if (runtime == NULL || logical_cpu_count == 0U ||
        logical_cpu_count > DAK_PROCESSOR_MAX_LOGICAL_CPUS ||
        topology_generation == 0U)
        return DAK_PROCESSOR_INVALID_ARGUMENT;

    zero_memory(runtime, sizeof(*runtime));
    runtime->magic = DAK_PROCESSOR_POWER_RUNTIME_MAGIC;
    runtime->logical_cpu_count = logical_cpu_count;
    runtime->topology_generation = topology_generation;
    runtime->automatic_apply_enabled = 1U;
    runtime->active_profile = DAK_PROCESSOR_POWER_BALANCED;
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_power_register_discovered(
    DakProcessorPowerRuntime *runtime,
    uint32_t adapter_id,
    DakProcessorPowerAdapterKind kind,
    uint32_t hardware_features
) {
    if (!runtime_valid(runtime) || adapter_id == 0U ||
        !adapter_kind_valid(kind))
        return DAK_PROCESSOR_INVALID_ARGUMENT;

    const size_t existing = find_adapter(runtime, adapter_id);
    if (existing != DAK_PROCESSOR_POWER_MAX_ADAPTERS) {
        DakProcessorPowerAdapter *adapter = &runtime->adapters[existing];
        if (adapter->kind != kind ||
            adapter->state != DAK_POWER_ADAPTER_DISCOVERED)
            return DAK_PROCESSOR_INVALID_STATE;
        adapter->hardware_features = hardware_features;
        return DAK_PROCESSOR_OK;
    }

    if (runtime->adapter_count >= DAK_PROCESSOR_POWER_MAX_ADAPTERS)
        return DAK_PROCESSOR_OUTPUT_TOO_LARGE;

    DakProcessorPowerAdapter *adapter =
        &runtime->adapters[runtime->adapter_count++];
    zero_memory(adapter, sizeof(*adapter));
    adapter->adapter_id = adapter_id;
    adapter->kind = kind;
    adapter->state = DAK_POWER_ADAPTER_DISCOVERED;
    adapter->hardware_features = hardware_features;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus validate_qualified_adapter(
    const DakProcessorPowerAdapter *adapter
) {
    if (adapter == NULL || adapter->adapter_id == 0U ||
        !adapter_kind_valid(adapter->kind) ||
        adapter->state != DAK_POWER_ADAPTER_QUALIFIED)
        return DAK_PROCESSOR_INVALID_ARGUMENT;

    if ((adapter->platform.capabilities &
         DAK_PROCESSOR_CAP_POWER_CONTROL) == 0U)
        return DAK_PROCESSOR_ACCESS_DENIED;

    if (adapter->kind == DAK_POWER_ADAPTER_FREQUENCY) {
        if (adapter->platform.set_frequency_cap == NULL)
            return DAK_PROCESSOR_ACCESS_DENIED;
        if (adapter->minimum_khz == 0U ||
            adapter->minimum_khz > adapter->target_khz ||
            adapter->target_khz > adapter->maximum_khz)
            return DAK_PROCESSOR_INVALID_ARGUMENT;
    } else if (adapter->platform.set_power_profile == NULL) {
        return DAK_PROCESSOR_ACCESS_DENIED;
    }

    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_power_register_qualified(
    DakProcessorPowerRuntime *runtime,
    const DakProcessorPowerAdapter *adapter
) {
    if (!runtime_valid(runtime)) return DAK_PROCESSOR_INVALID_ARGUMENT;

    const DakProcessorStatus validation =
        validate_qualified_adapter(adapter);
    if (validation != DAK_PROCESSOR_OK) return validation;

    const size_t existing = find_adapter(runtime, adapter->adapter_id);
    size_t destination = existing;
    if (existing != DAK_PROCESSOR_POWER_MAX_ADAPTERS) {
        const DakProcessorPowerAdapter *current =
            &runtime->adapters[existing];
        if (current->kind != adapter->kind ||
            current->state != DAK_POWER_ADAPTER_DISCOVERED)
            return DAK_PROCESSOR_INVALID_STATE;
    } else {
        if (runtime->adapter_count >= DAK_PROCESSOR_POWER_MAX_ADAPTERS)
            return DAK_PROCESSOR_OUTPUT_TOO_LARGE;
        destination = runtime->adapter_count++;
    }

    runtime->adapters[destination] = *adapter;

    /* Registration activates the policy only after the driver is qualified. */
    if (runtime->automatic_apply_enabled != 0U)
        return dak_processor_power_apply(runtime);
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_power_set_automatic(
    DakProcessorPowerRuntime *runtime,
    int enabled
) {
    if (!runtime_valid(runtime) || (enabled != 0 && enabled != 1))
        return DAK_PROCESSOR_INVALID_ARGUMENT;

    runtime->automatic_apply_enabled = enabled != 0 ? 1U : 0U;
    if (runtime->automatic_apply_enabled != 0U)
        return dak_processor_power_apply(runtime);
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_power_set_profile(
    DakProcessorPowerRuntime *runtime,
    DakProcessorPowerProfile profile
) {
    if (!runtime_valid(runtime) ||
        (unsigned)profile > (unsigned)DAK_PROCESSOR_POWER_THERMAL_GUARD)
        return DAK_PROCESSOR_INVALID_ARGUMENT;

    runtime->active_profile = profile;
    if (runtime->automatic_apply_enabled != 0U)
        return dak_processor_power_apply(runtime);
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_power_apply(
    DakProcessorPowerRuntime *runtime
) {
    if (!runtime_valid(runtime)) return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (runtime->automatic_apply_enabled == 0U)
        return DAK_PROCESSOR_ACCESS_DENIED;

    runtime->frequency_apply_count = 0U;
    runtime->thermal_apply_count = 0U;
    size_t qualified_count = 0U;

    for (size_t i = 0U; i < runtime->adapter_count; ++i) {
        const DakProcessorPowerAdapter *adapter = &runtime->adapters[i];
        if (adapter->state != DAK_POWER_ADAPTER_QUALIFIED) continue;
        ++qualified_count;

        for (uint32_t cpu_id = 0U;
             cpu_id < runtime->logical_cpu_count; ++cpu_id) {
            DakProcessorStatus status;
            if (adapter->kind == DAK_POWER_ADAPTER_FREQUENCY) {
                status = dak_processor_apply_frequency_cap(
                    &adapter->platform,
                    cpu_id,
                    adapter->minimum_khz,
                    adapter->target_khz,
                    adapter->maximum_khz,
                    runtime->topology_generation
                );
                if (status == DAK_PROCESSOR_OK)
                    ++runtime->frequency_apply_count;
            } else if (adapter->kind == DAK_POWER_ADAPTER_THERMAL) {
                status = dak_processor_apply_power_profile(
                    &adapter->platform,
                    cpu_id,
                    runtime->active_profile,
                    runtime->topology_generation
                );
                if (status == DAK_PROCESSOR_OK)
                    ++runtime->thermal_apply_count;
            } else {
                return DAK_PROCESSOR_INVALID_STATE;
            }
            if (status != DAK_PROCESSOR_OK) return status;
        }
    }

    return qualified_count == 0U
        ? DAK_PROCESSOR_UNSUPPORTED
        : DAK_PROCESSOR_OK;
}
