#include "desktop_services.h"

static uint64_t service_capability_mask(DakDesktopServiceId service_id) {
    switch (service_id) {
    case DAK_DESKTOP_SERVICE_SHELL:
        return DAK_DESKTOP_CAP_SHELL_OBSERVE |
               DAK_DESKTOP_CAP_SHELL_CONTROL |
               DAK_DESKTOP_CAP_WINDOW_OBSERVE |
               DAK_DESKTOP_CAP_WINDOW_CONTROL |
               DAK_DESKTOP_CAP_FS_READ |
               DAK_DESKTOP_CAP_FS_WRITE |
               DAK_DESKTOP_CAP_DEVICE_READ |
               DAK_DESKTOP_CAP_IDENTITY_MANAGE |
               DAK_DESKTOP_CAP_CLOCK_READ;
    case DAK_DESKTOP_SERVICE_WINDOW:
        return DAK_DESKTOP_CAP_WINDOW_OBSERVE |
               DAK_DESKTOP_CAP_WINDOW_CONTROL |
               DAK_DESKTOP_CAP_SHELL_OBSERVE;
    case DAK_DESKTOP_SERVICE_FILESYSTEM:
        return DAK_DESKTOP_CAP_FS_READ |
               DAK_DESKTOP_CAP_FS_WRITE |
               DAK_DESKTOP_CAP_FS_MANAGE |
               DAK_DESKTOP_CAP_CLIPBOARD_READ |
               DAK_DESKTOP_CAP_CLIPBOARD_WRITE |
               DAK_DESKTOP_CAP_DEVICE_CONTROL |
               DAK_DESKTOP_CAP_SETTINGS_WRITE;
    case DAK_DESKTOP_SERVICE_SETTINGS:
        return DAK_DESKTOP_CAP_SETTINGS_READ |
               DAK_DESKTOP_CAP_SETTINGS_WRITE |
               DAK_DESKTOP_CAP_IDENTITY_MANAGE |
               DAK_DESKTOP_CAP_SECURITY_MANAGE;
    case DAK_DESKTOP_SERVICE_SECURITY:
        return DAK_DESKTOP_CAP_SECURITY_READ |
               DAK_DESKTOP_CAP_SECURITY_MANAGE |
               DAK_DESKTOP_CAP_IDENTITY_MANAGE;
    case DAK_DESKTOP_SERVICE_ADMINISTRATION:
        return DAK_DESKTOP_CAP_PROCESS_READ |
               DAK_DESKTOP_CAP_PROCESS_CONTROL |
               DAK_DESKTOP_CAP_DEVICE_READ |
               DAK_DESKTOP_CAP_DEVICE_CONTROL |
               DAK_DESKTOP_CAP_SETTINGS_READ |
               DAK_DESKTOP_CAP_SETTINGS_WRITE |
               DAK_DESKTOP_CAP_SECURITY_READ |
               DAK_DESKTOP_CAP_SECURITY_MANAGE |
               DAK_DESKTOP_CAP_FS_WRITE;
    case DAK_DESKTOP_SERVICE_DEVICES:
        return DAK_DESKTOP_CAP_DEVICE_READ |
               DAK_DESKTOP_CAP_DEVICE_CONTROL |
               DAK_DESKTOP_CAP_MEDIA_CONTROL |
               DAK_DESKTOP_CAP_FS_WRITE;
    case DAK_DESKTOP_SERVICE_POWER:
        return DAK_DESKTOP_CAP_POWER_CONTROL;
    case DAK_DESKTOP_SERVICE_INVALID:
        break;
    }
    return 0u;
}

DakDesktopServiceId dak_desktop_feature_service(uint16_t feature_id) {
    if (feature_id == 0u || feature_id > DAK_DESKTOP_FEATURE_COUNT) {
        return DAK_DESKTOP_SERVICE_INVALID;
    }
    if (feature_id <= 20u) return DAK_DESKTOP_SERVICE_SHELL;
    if (feature_id <= 35u) return DAK_DESKTOP_SERVICE_WINDOW;
    if (feature_id <= 55u) return DAK_DESKTOP_SERVICE_FILESYSTEM;
    if (feature_id <= 75u) return DAK_DESKTOP_SERVICE_SETTINGS;
    if (feature_id <= 90u) return DAK_DESKTOP_SERVICE_SECURITY;
    if (feature_id <= 110u) return DAK_DESKTOP_SERVICE_ADMINISTRATION;
    if (feature_id <= 129u || feature_id == 131u)
        return DAK_DESKTOP_SERVICE_DEVICES;
    return DAK_DESKTOP_SERVICE_POWER;
}

uint64_t dak_desktop_feature_capability(uint16_t feature_id) {
    if (feature_id == 0u || feature_id > DAK_DESKTOP_FEATURE_COUNT) return 0u;

    if (feature_id <= 20u) {
        switch (feature_id) {
        case 2u: case 14u:
            return DAK_DESKTOP_CAP_SHELL_CONTROL;
        case 5u:
            return DAK_DESKTOP_CAP_CLOCK_READ;
        case 8u: case 16u: case 17u:
            return DAK_DESKTOP_CAP_DEVICE_READ;
        case 10u:
            return DAK_DESKTOP_CAP_WINDOW_OBSERVE;
        case 11u: case 18u:
            return DAK_DESKTOP_CAP_WINDOW_CONTROL;
        case 12u:
            return DAK_DESKTOP_CAP_FS_READ;
        case 13u:
            return DAK_DESKTOP_CAP_FS_WRITE;
        case 20u:
            return DAK_DESKTOP_CAP_IDENTITY_MANAGE;
        default:
            return DAK_DESKTOP_CAP_SHELL_OBSERVE;
        }
    }

    if (feature_id <= 35u) {
        switch (feature_id) {
        case 23u: case 24u: case 25u: case 26u:
        case 28u: case 31u: case 34u: case 35u:
            return DAK_DESKTOP_CAP_WINDOW_CONTROL;
        case 32u: case 33u:
            return DAK_DESKTOP_CAP_SHELL_OBSERVE;
        default:
            return DAK_DESKTOP_CAP_WINDOW_OBSERVE;
        }
    }

    if (feature_id <= 55u) {
        switch (feature_id) {
        case 46u: case 54u:
            return DAK_DESKTOP_CAP_FS_WRITE;
        case 48u:
            return DAK_DESKTOP_CAP_DEVICE_CONTROL;
        case 50u:
            return DAK_DESKTOP_CAP_FS_MANAGE;
        case 51u:
            return DAK_DESKTOP_CAP_CLIPBOARD_WRITE;
        case 52u:
            return DAK_DESKTOP_CAP_CLIPBOARD_READ;
        case 55u:
            return DAK_DESKTOP_CAP_SETTINGS_WRITE;
        default:
            return DAK_DESKTOP_CAP_FS_READ;
        }
    }

    if (feature_id <= 75u) {
        switch (feature_id) {
        case 58u: case 59u: case 60u: case 61u:
        case 62u: case 63u: case 65u: case 67u:
        case 73u: case 74u:
            return DAK_DESKTOP_CAP_SETTINGS_WRITE;
        case 68u: case 69u: case 70u: case 71u: case 72u:
            return DAK_DESKTOP_CAP_IDENTITY_MANAGE;
        case 75u:
            return DAK_DESKTOP_CAP_SECURITY_MANAGE;
        default:
            return DAK_DESKTOP_CAP_SETTINGS_READ;
        }
    }

    if (feature_id <= 90u) {
        if (feature_id == 87u) return DAK_DESKTOP_CAP_SECURITY_READ;
        if (feature_id == 79u || feature_id == 86u) {
            return DAK_DESKTOP_CAP_IDENTITY_MANAGE;
        }
        return DAK_DESKTOP_CAP_SECURITY_MANAGE;
    }

    if (feature_id <= 110u) {
        switch (feature_id) {
        case 94u: case 95u: case 101u: case 102u:
        case 106u: case 107u:
            return DAK_DESKTOP_CAP_PROCESS_CONTROL;
        case 98u: case 109u:
            return DAK_DESKTOP_CAP_DEVICE_READ;
        case 99u: case 100u:
            return DAK_DESKTOP_CAP_DEVICE_CONTROL;
        case 103u:
            return DAK_DESKTOP_CAP_SETTINGS_READ;
        case 104u:
            return DAK_DESKTOP_CAP_SETTINGS_WRITE;
        case 105u:
            return DAK_DESKTOP_CAP_SECURITY_MANAGE;
        case 108u:
            return DAK_DESKTOP_CAP_FS_WRITE;
        case 110u:
            return DAK_DESKTOP_CAP_SECURITY_READ;
        default:
            return DAK_DESKTOP_CAP_PROCESS_READ;
        }
    }

    if (feature_id == 131u) return DAK_DESKTOP_CAP_DEVICE_READ;

    if (feature_id <= 129u) {
        switch (feature_id) {
        case 111u: case 112u: case 113u: case 115u:
        case 116u: case 117u: case 118u: case 119u:
        case 120u: case 122u: case 125u:
            return DAK_DESKTOP_CAP_DEVICE_CONTROL;
        case 123u: case 126u: case 128u:
            return DAK_DESKTOP_CAP_MEDIA_CONTROL;
        case 127u: case 129u:
            return DAK_DESKTOP_CAP_FS_WRITE;
        default:
            return DAK_DESKTOP_CAP_DEVICE_READ;
        }
    }

    return DAK_DESKTOP_CAP_POWER_CONTROL;
}

DakDesktopStatus dak_desktop_registry_init(DakDesktopRegistry *registry) {
    uint32_t index;
    if (registry == NULL) return DAK_DESKTOP_STATUS_INVALID_ARGUMENT;

    registry->abi_version = DAK_DESKTOP_SERVICE_ABI_VERSION;
    registry->struct_size = (uint32_t)sizeof(*registry);
    registry->initialized = 1u;
    registry->provider_count = 0u;
    registry->epoch = 1u;
    for (index = 0u; index < DAK_DESKTOP_PROVIDER_COUNT; ++index) {
        registry->provider_present[index] = 0u;
        registry->providers[index].abi_version = 0u;
        registry->providers[index].struct_size = 0u;
        registry->providers[index].service_id = 0u;
        registry->providers[index].max_payload_bytes = 0u;
        registry->providers[index].supported_capabilities = 0u;
        registry->providers[index].context = NULL;
        registry->providers[index].dispatch = NULL;
    }
    return DAK_DESKTOP_STATUS_OK;
}

DakDesktopStatus dak_desktop_provider_register(
    DakDesktopRegistry *registry,
    const DakDesktopProvider *provider
) {
    uint32_t index;
    DakDesktopServiceId service_id;
    uint64_t allowed_capabilities;

    if (registry == NULL || provider == NULL) {
        return DAK_DESKTOP_STATUS_INVALID_ARGUMENT;
    }
    if (registry->initialized != 1u ||
        registry->abi_version != DAK_DESKTOP_SERVICE_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry)) {
        return DAK_DESKTOP_STATUS_REGISTRY_NOT_READY;
    }
    if (provider->abi_version != DAK_DESKTOP_SERVICE_ABI_VERSION ||
        provider->struct_size != (uint32_t)sizeof(*provider)) {
        return DAK_DESKTOP_STATUS_UNSUPPORTED_ABI;
    }
    if (provider->service_id < (uint32_t)DAK_DESKTOP_SERVICE_SHELL ||
        provider->service_id > (uint32_t)DAK_DESKTOP_SERVICE_POWER ||
        provider->dispatch == NULL ||
        provider->max_payload_bytes == 0u ||
        provider->max_payload_bytes > DAK_DESKTOP_MAX_PAYLOAD_BYTES ||
        provider->supported_capabilities == 0u ||
        (provider->supported_capabilities & ~DAK_DESKTOP_CAP_KNOWN_MASK) != 0u) {
        return DAK_DESKTOP_STATUS_INVALID_ARGUMENT;
    }

    service_id = (DakDesktopServiceId)provider->service_id;
    allowed_capabilities = service_capability_mask(service_id);
    if ((provider->supported_capabilities & ~allowed_capabilities) != 0u) {
        return DAK_DESKTOP_STATUS_ACCESS_DENIED;
    }

    index = provider->service_id - 1u;
    if (registry->provider_present[index] != 0u) {
        return DAK_DESKTOP_STATUS_DUPLICATE_PROVIDER;
    }

    registry->providers[index] = *provider;
    registry->provider_present[index] = 1u;
    ++registry->provider_count;
    ++registry->epoch;
    return DAK_DESKTOP_STATUS_OK;
}

static int principal_valid(const DakDesktopPrincipal *principal) {
    if (principal == NULL || principal->process_id == 0u ||
        principal->process_generation == 0u || principal->reserved != 0u) {
        return 0;
    }
    if ((principal->flags & ~DAK_DESKTOP_PRINCIPAL_KNOWN_FLAGS) != 0u) return 0;
    if ((principal->capabilities & ~DAK_DESKTOP_CAP_KNOWN_MASK) != 0u) return 0;
    return 1;
}

DakDesktopStatus dak_desktop_dispatch(
    const DakDesktopRegistry *registry,
    const DakDesktopPrincipal *principal,
    const DakDesktopRequest *request
) {
    DakDesktopServiceId service_id;
    const DakDesktopProvider *provider;
    uint64_t required_capability;
    uint32_t provider_index;
    size_t produced = 0u;
    int provider_status;

    if (request != NULL && request->output_size != NULL) {
        *request->output_size = 0u;
    }
    if (registry == NULL || principal == NULL || request == NULL ||
        request->output_size == NULL) {
        return DAK_DESKTOP_STATUS_INVALID_ARGUMENT;
    }
    if (registry->initialized != 1u ||
        registry->abi_version != DAK_DESKTOP_SERVICE_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry)) {
        return DAK_DESKTOP_STATUS_REGISTRY_NOT_READY;
    }
    if (request->abi_version != DAK_DESKTOP_SERVICE_ABI_VERSION ||
        request->struct_size != (uint32_t)sizeof(*request)) {
        return DAK_DESKTOP_STATUS_UNSUPPORTED_ABI;
    }
    if (!principal_valid(principal)) return DAK_DESKTOP_STATUS_INVALID_PRINCIPAL;
    if ((principal->flags & DAK_DESKTOP_PRINCIPAL_IN_INTERRUPT) != 0u) {
        return DAK_DESKTOP_STATUS_INTERRUPT_CONTEXT;
    }
    if (request->flags != 0u || request->request_id == 0u) {
        return DAK_DESKTOP_STATUS_INVALID_ARGUMENT;
    }
    if (request->feature_id == 0u ||
        request->feature_id > DAK_DESKTOP_FEATURE_COUNT) {
        return DAK_DESKTOP_STATUS_UNKNOWN_FEATURE;
    }
    if ((request->input_size != 0u && request->input == NULL) ||
        (request->output_capacity != 0u && request->output == NULL)) {
        return DAK_DESKTOP_STATUS_INVALID_ARGUMENT;
    }
    if (request->input_size > DAK_DESKTOP_MAX_PAYLOAD_BYTES ||
        request->output_capacity > DAK_DESKTOP_MAX_PAYLOAD_BYTES) {
        return DAK_DESKTOP_STATUS_PAYLOAD_TOO_LARGE;
    }
    if ((principal->flags & (DAK_DESKTOP_PRINCIPAL_SESSION_ACTIVE |
                            DAK_DESKTOP_PRINCIPAL_KERNEL_TASK)) == 0u &&
        request->feature_id != 20u &&
        request->feature_id != 72u &&
        request->feature_id != 130u) {
        return DAK_DESKTOP_STATUS_ACCESS_DENIED;
    }

    service_id = dak_desktop_feature_service(request->feature_id);
    required_capability = dak_desktop_feature_capability(request->feature_id);
    if (service_id == DAK_DESKTOP_SERVICE_INVALID || required_capability == 0u) {
        return DAK_DESKTOP_STATUS_UNKNOWN_FEATURE;
    }
    if ((principal->capabilities & required_capability) != required_capability) {
        return DAK_DESKTOP_STATUS_ACCESS_DENIED;
    }

    provider_index = (uint32_t)service_id - 1u;
    if (registry->provider_present[provider_index] == 0u) {
        return DAK_DESKTOP_STATUS_PROVIDER_UNAVAILABLE;
    }
    provider = &registry->providers[provider_index];
    if (provider->abi_version != DAK_DESKTOP_SERVICE_ABI_VERSION ||
        provider->struct_size != (uint32_t)sizeof(*provider) ||
        provider->service_id != (uint32_t)service_id ||
        provider->dispatch == NULL) {
        return DAK_DESKTOP_STATUS_UNSUPPORTED_ABI;
    }
    if (request->input_size > provider->max_payload_bytes ||
        request->output_capacity > provider->max_payload_bytes) {
        return DAK_DESKTOP_STATUS_PAYLOAD_TOO_LARGE;
    }
    if ((provider->supported_capabilities & required_capability) !=
        required_capability) {
        return DAK_DESKTOP_STATUS_ACCESS_DENIED;
    }

    provider_status = provider->dispatch(
        provider->context,
        request->feature_id,
        principal,
        request->input,
        request->input_size,
        request->output,
        request->output_capacity,
        &produced
    );
    if (provider_status != 0) return DAK_DESKTOP_STATUS_PROVIDER_FAILURE;
    if (produced > request->output_capacity ||
        produced > provider->max_payload_bytes) {
        return DAK_DESKTOP_STATUS_OUTPUT_TOO_SMALL;
    }
    *request->output_size = produced;
    return DAK_DESKTOP_STATUS_OK;
}

uint32_t dak_desktop_registry_provider_count(const DakDesktopRegistry *registry) {
    if (registry == NULL || registry->initialized != 1u ||
        registry->abi_version != DAK_DESKTOP_SERVICE_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry)) {
        return 0u;
    }
    return registry->provider_count;
}

uint32_t dak_desktop_feature_count(void) {
    return DAK_DESKTOP_FEATURE_COUNT;
}

const char *dak_desktop_status_name(DakDesktopStatus status) {
    switch (status) {
    case DAK_DESKTOP_STATUS_OK: return "ok";
    case DAK_DESKTOP_STATUS_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_DESKTOP_STATUS_UNSUPPORTED_ABI: return "unsupported-abi";
    case DAK_DESKTOP_STATUS_UNKNOWN_FEATURE: return "unknown-feature";
    case DAK_DESKTOP_STATUS_PROVIDER_UNAVAILABLE: return "provider-unavailable";
    case DAK_DESKTOP_STATUS_ACCESS_DENIED: return "access-denied";
    case DAK_DESKTOP_STATUS_PAYLOAD_TOO_LARGE: return "payload-too-large";
    case DAK_DESKTOP_STATUS_OUTPUT_TOO_SMALL: return "output-too-small";
    case DAK_DESKTOP_STATUS_INTERRUPT_CONTEXT: return "interrupt-context";
    case DAK_DESKTOP_STATUS_DUPLICATE_PROVIDER: return "duplicate-provider";
    case DAK_DESKTOP_STATUS_PROVIDER_FAILURE: return "provider-failure";
    case DAK_DESKTOP_STATUS_INVALID_PRINCIPAL: return "invalid-principal";
    case DAK_DESKTOP_STATUS_REGISTRY_NOT_READY: return "registry-not-ready";
    }
    return "unknown-status";
}
