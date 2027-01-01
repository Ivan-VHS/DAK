#include "dak/platform/service_registry.h"

#include <string.h>

static int name_valid(const char *name, size_t *length_out) {
    size_t length = 0u;
    if (name == NULL || length_out == NULL) return 0;
    while (length <= DAK_SERVICE_NAME_MAX && name[length] != '\0') {
        const unsigned char value = (unsigned char)name[length];
        if (!((value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
              (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
              (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
              value == (unsigned char)'.' || value == (unsigned char)'_' ||
              value == (unsigned char)'-')) {
            return 0;
        }
        ++length;
    }
    if (length == 0u || length > DAK_SERVICE_NAME_MAX || name[length] != '\0') {
        return 0;
    }
    *length_out = length;
    return 1;
}

static int state_valid(uint32_t state) {
    return state >= (uint32_t)DAK_SERVICE_REGISTERED &&
           state <= (uint32_t)DAK_SERVICE_DISABLED;
}

static int transition_allowed(DakServiceStateV1 current, DakServiceStateV1 next) {
    switch (current) {
    case DAK_SERVICE_REGISTERED:
        return next == DAK_SERVICE_STARTING || next == DAK_SERVICE_DISABLED ||
               next == DAK_SERVICE_FAILED;
    case DAK_SERVICE_STARTING:
        return next == DAK_SERVICE_RUNNING || next == DAK_SERVICE_STOPPING ||
               next == DAK_SERVICE_FAILED;
    case DAK_SERVICE_RUNNING:
        return next == DAK_SERVICE_STOPPING || next == DAK_SERVICE_FAILED;
    case DAK_SERVICE_STOPPING:
        return next == DAK_SERVICE_STOPPED || next == DAK_SERVICE_FAILED;
    case DAK_SERVICE_STOPPED:
        return next == DAK_SERVICE_STARTING || next == DAK_SERVICE_DISABLED;
    case DAK_SERVICE_FAILED:
        return next == DAK_SERVICE_STARTING || next == DAK_SERVICE_STOPPED ||
               next == DAK_SERVICE_DISABLED;
    case DAK_SERVICE_DISABLED:
        return next == DAK_SERVICE_STARTING;
    default:
        return 0;
    }
}

static int dependencies_ready(
    const DakServiceRegistryV1 *registry,
    uint64_t dependencies
) {
    for (uint32_t index = 0u; index < registry->count; ++index) {
        if ((dependencies & (UINT64_C(1) << index)) != 0u &&
            registry->services[index].state != (uint32_t)DAK_SERVICE_RUNNING) {
            return 0;
        }
    }
    return 1;
}

DakServiceStatusV1 dak_service_registry_init(DakServiceRegistryV1 *registry) {
    if (registry == NULL) return DAK_SERVICE_INVALID_ARGUMENT;
    memset(registry, 0, sizeof(*registry));
    registry->abi_version = DAK_SERVICE_REGISTRY_ABI_VERSION;
    registry->struct_size = (uint32_t)sizeof(*registry);
    registry->generation = 1u;
    return DAK_SERVICE_OK;
}

DakServiceStatusV1 dak_service_registry_register(
    DakServiceRegistryV1 *registry,
    uint32_t id,
    const char *name,
    uint32_t flags,
    uint64_t dependencies
) {
    size_t name_length = 0u;
    uint64_t valid_dependencies;
    if (registry == NULL || id == 0u ||
        (flags & ~DAK_SERVICE_FLAG_SYSTEM_APP) != 0u ||
        !name_valid(name, &name_length)) {
        return DAK_SERVICE_INVALID_ARGUMENT;
    }
    if (registry->abi_version != DAK_SERVICE_REGISTRY_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry) ||
        registry->count > DAK_SERVICE_REGISTRY_MAX_SERVICES ||
        registry->reserved != 0u || registry->generation == 0u) {
        return DAK_SERVICE_ABI_MISMATCH;
    }
    if (dak_service_registry_validate(registry) != DAK_SERVICE_OK) {
        return DAK_SERVICE_INVALID_STATE;
    }
    if (registry->count == DAK_SERVICE_REGISTRY_MAX_SERVICES) {
        return DAK_SERVICE_CAPACITY;
    }
    valid_dependencies = registry->count == 0u ? 0u :
        ((UINT64_C(1) << registry->count) - 1u);
    if ((dependencies & ~valid_dependencies) != 0u) {
        return DAK_SERVICE_INVALID_ARGUMENT;
    }
    for (uint32_t index = 0u; index < registry->count; ++index) {
        if (registry->services[index].id == id ||
            strcmp(registry->services[index].name, name) == 0) {
            return DAK_SERVICE_DUPLICATE;
        }
    }
    if (registry->generation == UINT64_MAX) return DAK_SERVICE_OVERFLOW;

    DakServiceDescriptorV1 descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.id = id;
    descriptor.flags = flags;
    descriptor.dependencies = dependencies;
    descriptor.state = (uint32_t)DAK_SERVICE_REGISTERED;
    descriptor.generation = registry->generation + 1u;
    memcpy(descriptor.name, name, name_length);
    descriptor.name[name_length] = '\0';

    registry->services[registry->count] = descriptor;
    ++registry->count;
    ++registry->generation;
    return DAK_SERVICE_OK;
}

DakServiceStatusV1 dak_service_registry_transition(
    DakServiceRegistryV1 *registry,
    uint32_t id,
    DakServiceStateV1 next_state
) {
    DakServiceDescriptorV1 *service = NULL;
    if (registry == NULL || id == 0u || !state_valid((uint32_t)next_state)) {
        return DAK_SERVICE_INVALID_ARGUMENT;
    }
    if (dak_service_registry_validate(registry) != DAK_SERVICE_OK) {
        return DAK_SERVICE_INVALID_STATE;
    }
    for (uint32_t index = 0u; index < registry->count; ++index) {
        if (registry->services[index].id == id) {
            service = &registry->services[index];
            break;
        }
    }
    if (service == NULL) return DAK_SERVICE_NOT_FOUND;
    const DakServiceStateV1 current = (DakServiceStateV1)service->state;
    if (!transition_allowed(current, next_state)) return DAK_SERVICE_INVALID_TRANSITION;
    if (next_state == DAK_SERVICE_RUNNING &&
        !dependencies_ready(registry, service->dependencies)) {
        return DAK_SERVICE_DEPENDENCY_NOT_READY;
    }
    if (next_state == DAK_SERVICE_STARTING && current == DAK_SERVICE_FAILED) {
        if (service->restart_count == UINT32_MAX) return DAK_SERVICE_OVERFLOW;
        ++service->restart_count;
    }
    if (service->generation == UINT64_MAX || registry->generation == UINT64_MAX) {
        return DAK_SERVICE_OVERFLOW;
    }
    service->state = (uint32_t)next_state;
    ++service->generation;
    ++registry->generation;
    return DAK_SERVICE_OK;
}

DakServiceStatusV1 dak_service_registry_validate(
    const DakServiceRegistryV1 *registry
) {
    if (registry == NULL) return DAK_SERVICE_INVALID_ARGUMENT;
    if (registry->abi_version != DAK_SERVICE_REGISTRY_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry) ||
        registry->count > DAK_SERVICE_REGISTRY_MAX_SERVICES ||
        registry->reserved != 0u || registry->generation == 0u) {
        return DAK_SERVICE_ABI_MISMATCH;
    }
    for (uint32_t index = 0u; index < registry->count; ++index) {
        const DakServiceDescriptorV1 *service = &registry->services[index];
        size_t name_length = 0u;
        const uint64_t allowed_dependencies = index == 0u ? 0u :
            ((UINT64_C(1) << index) - 1u);
        if (service->id == 0u ||
            (service->flags & ~DAK_SERVICE_FLAG_SYSTEM_APP) != 0u ||
            !state_valid(service->state) || service->generation == 0u ||
            (service->dependencies & ~allowed_dependencies) != 0u ||
            !name_valid(service->name, &name_length)) {
            return DAK_SERVICE_INVALID_STATE;
        }
        for (uint32_t other = index + 1u; other < registry->count; ++other) {
            if (service->id == registry->services[other].id ||
                strcmp(service->name, registry->services[other].name) == 0) {
                return DAK_SERVICE_INVALID_STATE;
            }
        }
    }
    return DAK_SERVICE_OK;
}

DakServiceStatusV1 dak_service_registry_snapshot(
    const DakServiceRegistryV1 *registry,
    uint64_t metrics[6]
) {
    uint64_t running = 0u;
    uint64_t failed = 0u;
    uint64_t dependency_errors = 0u;
    uint64_t restart_loops = 0u;
    uint64_t system_apps = 0u;
    if (metrics == NULL) return DAK_SERVICE_INVALID_ARGUMENT;
    memset(metrics, 0, sizeof(uint64_t) * 6u);
    DakServiceStatusV1 status = dak_service_registry_validate(registry);
    if (status != DAK_SERVICE_OK) return status;

    for (uint32_t index = 0u; index < registry->count; ++index) {
        const DakServiceDescriptorV1 *service = &registry->services[index];
        if (service->state == (uint32_t)DAK_SERVICE_RUNNING) ++running;
        if (service->state == (uint32_t)DAK_SERVICE_FAILED) ++failed;
        if ((service->flags & DAK_SERVICE_FLAG_SYSTEM_APP) != 0u) ++system_apps;
        if (service->restart_count >= 3u) ++restart_loops;
        if ((service->state == (uint32_t)DAK_SERVICE_STARTING ||
             service->state == (uint32_t)DAK_SERVICE_RUNNING) &&
            !dependencies_ready(registry, service->dependencies)) {
            ++dependency_errors;
        }
    }

    metrics[0] = registry->count;
    metrics[1] = running;
    metrics[2] = failed;
    metrics[3] = dependency_errors;
    metrics[4] = restart_loops;
    metrics[5] = system_apps;
    return DAK_SERVICE_OK;
}
