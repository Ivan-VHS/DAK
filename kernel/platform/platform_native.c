#include "dak/platform/platform.h"

#include <limits.h>
#include <string.h>

static int integer_fits_dabi64(uint64_t value) {
    return value <= DAK_PLATFORM_MAX_SAFE_INTEGER;
}

static int boolean_value(uint32_t value) {
    return value <= 1u;
}

static void snapshot_reset(
    DakPlatformSnapshotV1 *snapshot,
    DakPlatformDomainV1 domain,
    uint64_t generation,
    uint32_t metric_count
) {
    memset(snapshot, 0, sizeof(*snapshot));
    snapshot->abi_version = DAK_PLATFORM_ABI_VERSION;
    snapshot->struct_size = (uint32_t)sizeof(*snapshot);
    snapshot->domain = (uint32_t)domain;
    snapshot->metric_count = metric_count;
    snapshot->generation = generation;
}

DakPlatformStatusV1 dak_platform_provider_validate(
    const DakPlatformProvidersV1 *providers
) {
    if (providers == NULL) return DAK_PLATFORM_INVALID_ARGUMENT;
    if (providers->abi_version != DAK_PLATFORM_ABI_VERSION ||
        providers->struct_size != (uint32_t)sizeof(*providers)) {
        return DAK_PLATFORM_ABI_MISMATCH;
    }
    if (providers->generation == 0u ||
        ((providers->lock == NULL) != (providers->unlock == NULL))) {
        return DAK_PLATFORM_INVALID_PROVIDER_STATE;
    }
    return DAK_PLATFORM_OK;
}

DakPlatformStatusV1 dak_platform_snapshot_validate(
    const DakPlatformSnapshotV1 *snapshot
) {
    if (snapshot == NULL) return DAK_PLATFORM_INVALID_ARGUMENT;
    if (snapshot->abi_version != DAK_PLATFORM_ABI_VERSION ||
        snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->generation == 0u ||
        snapshot->metric_count > DAK_PLATFORM_METRIC_CAPACITY) {
        return DAK_PLATFORM_ABI_MISMATCH;
    }

    if (!integer_fits_dabi64(snapshot->generation)) {
        return DAK_PLATFORM_OVERFLOW;
    }
    for (uint32_t index = 0u; index < snapshot->metric_count; ++index) {
        if (!integer_fits_dabi64(snapshot->metrics[index])) {
            return DAK_PLATFORM_OVERFLOW;
        }
    }

    switch ((DakPlatformDomainV1)snapshot->domain) {
    case DAK_PLATFORM_DOMAIN_BOOT:
        if (snapshot->metric_count != 7u ||
            snapshot->metrics[0] != 1u ||
            (snapshot->metrics[1] != DAK_PLATFORM_FIRMWARE_BIOS &&
             snapshot->metrics[1] != DAK_PLATFORM_FIRMWARE_UEFI) ||
            (snapshot->metrics[2] != DAK_PLATFORM_BOOT_STAGE_KERNEL &&
             snapshot->metrics[2] != DAK_PLATFORM_BOOT_STAGE_USERSPACE) ||
            snapshot->metrics[3] != 1u ||
            snapshot->metrics[4] != 1u ||
            snapshot->metrics[5] > 1u ||
            snapshot->metrics[6] > 65535u) {
            return DAK_PLATFORM_INVALID_SNAPSHOT;
        }
        return DAK_PLATFORM_OK;

    case DAK_PLATFORM_DOMAIN_MEMORY:
        if (snapshot->metric_count != 6u ||
            snapshot->metrics[0] == 0u ||
            snapshot->metrics[0] != snapshot->metrics[1] + snapshot->metrics[2] ||
            snapshot->metrics[4] != snapshot->metrics[0] + snapshot->metrics[3] ||
            snapshot->metrics[1] > snapshot->metrics[0] ||
            snapshot->metrics[2] > snapshot->metrics[0] ||
            snapshot->metrics[5] != DAK_FRAME_PAGE_SIZE) {
            return DAK_PLATFORM_INVALID_SNAPSHOT;
        }
        return DAK_PLATFORM_OK;

    case DAK_PLATFORM_DOMAIN_NETWORK:
        if (snapshot->metric_count != 6u ||
            snapshot->metrics[0] == 0u ||
            snapshot->metrics[0] > DAK_NET_FIREWALL_MAX_RULES ||
            snapshot->metrics[1] > snapshot->metrics[0] ||
            snapshot->metrics[5] != 1u) {
            return DAK_PLATFORM_INVALID_SNAPSHOT;
        }
        return DAK_PLATFORM_OK;

    case DAK_PLATFORM_DOMAIN_SERVICES:
        if (snapshot->metric_count != 6u ||
            snapshot->metrics[1] > snapshot->metrics[0] ||
            snapshot->metrics[2] > snapshot->metrics[0] ||
            snapshot->metrics[1] + snapshot->metrics[2] > snapshot->metrics[0] ||
            snapshot->metrics[3] > snapshot->metrics[0] ||
            snapshot->metrics[4] > snapshot->metrics[0] ||
            snapshot->metrics[5] > snapshot->metrics[0]) {
            return DAK_PLATFORM_INVALID_SNAPSHOT;
        }
        return DAK_PLATFORM_OK;

    case DAK_PLATFORM_DOMAIN_CONFIGURATION:
        if (snapshot->metric_count != 6u ||
            snapshot->metrics[0] != DAK_CONFIG_STORE_ABI_VERSION ||
            snapshot->metrics[1] == 0u ||
            snapshot->metrics[3] > snapshot->metrics[2] ||
            snapshot->metrics[4] > DAK_PLATFORM_MAX_SAFE_INTEGER ||
            snapshot->metrics[5] != snapshot->metrics[2]) {
            return DAK_PLATFORM_INVALID_SNAPSHOT;
        }
        return DAK_PLATFORM_OK;

    default:
        return DAK_PLATFORM_UNSUPPORTED_DOMAIN;
    }
}

static DakPlatformStatusV1 read_boot_snapshot(
    const DakPlatformProvidersV1 *providers,
    DakPlatformSnapshotV1 *snapshot
) {
    const DakPlatformBootEvidenceV1 *boot = providers->boot;
    if (boot == NULL) return DAK_PLATFORM_PROVIDER_UNAVAILABLE;
    if (boot->abi_version != DAK_PLATFORM_ABI_VERSION ||
        boot->struct_size != (uint32_t)sizeof(*boot)) {
        return DAK_PLATFORM_ABI_MISMATCH;
    }
    if (boot->architecture_x86_64 != 1u ||
        (boot->firmware != DAK_PLATFORM_FIRMWARE_BIOS &&
         boot->firmware != DAK_PLATFORM_FIRMWARE_UEFI) ||
        (boot->completed_stage != DAK_PLATFORM_BOOT_STAGE_KERNEL &&
         boot->completed_stage != DAK_PLATFORM_BOOT_STAGE_USERSPACE) ||
        !boolean_value(boot->handoff_valid) ||
        !boolean_value(boot->initramfs_valid) ||
        !boolean_value(boot->secure_boot_enabled) ||
        boot->handoff_valid != 1u || boot->initramfs_valid != 1u ||
        boot->initramfs_entry_count > 65535u) {
        return DAK_PLATFORM_INVALID_PROVIDER_STATE;
    }

    snapshot_reset(snapshot, DAK_PLATFORM_DOMAIN_BOOT, providers->generation, 7u);
    snapshot->metrics[0] = 1u; /* x86_64 */
    snapshot->metrics[1] = boot->firmware;
    snapshot->metrics[2] = boot->completed_stage;
    snapshot->metrics[3] = boot->handoff_valid;
    snapshot->metrics[4] = boot->initramfs_valid;
    snapshot->metrics[5] = boot->secure_boot_enabled;
    snapshot->metrics[6] = boot->initramfs_entry_count;
    return DAK_PLATFORM_OK;
}

static DakPlatformStatusV1 read_memory_snapshot(
    const DakPlatformProvidersV1 *providers,
    DakPlatformSnapshotV1 *snapshot
) {
    const DAK_frame_allocator *memory = providers->memory;
    if (memory == NULL) return DAK_PLATFORM_PROVIDER_UNAVAILABLE;
    if (!DAK_frame_allocator_accounting_valid(memory)) {
        return DAK_PLATFORM_INVALID_PROVIDER_STATE;
    }

    snapshot_reset(snapshot, DAK_PLATFORM_DOMAIN_MEMORY, providers->generation, 6u);
    snapshot->metrics[0] = memory->total_pages;
    snapshot->metrics[1] = memory->free_pages;
    snapshot->metrics[2] = memory->allocated_pages;
    snapshot->metrics[3] = memory->reserved_pages;
    snapshot->metrics[4] = memory->managed_pages;
    snapshot->metrics[5] = memory->page_size;
    return DAK_PLATFORM_OK;
}

static DakPlatformStatusV1 read_network_snapshot(
    const DakPlatformProvidersV1 *providers,
    DakPlatformSnapshotV1 *snapshot
) {
    const dak_net_firewall *network = providers->network;
    if (network == NULL) return DAK_PLATFORM_PROVIDER_UNAVAILABLE;
    if (dak_net_firewall_validate(network) != DAK_NET_FIREWALL_OK ||
        network->capacity > DAK_NET_FIREWALL_MAX_RULES ||
        network->count > network->capacity) {
        return DAK_PLATFORM_INVALID_PROVIDER_STATE;
    }

    snapshot_reset(snapshot, DAK_PLATFORM_DOMAIN_NETWORK, providers->generation, 6u);
    snapshot->metrics[0] = (uint64_t)network->capacity;
    snapshot->metrics[1] = (uint64_t)network->count;
    snapshot->metrics[2] = network->stats.allowed_packets;
    snapshot->metrics[3] = network->stats.denied_packets;
    snapshot->metrics[4] = network->stats.invalid_packets;
    snapshot->metrics[5] = 1u; /* the policy table passed native validation */
    return DAK_PLATFORM_OK;
}

static DakPlatformStatusV1 read_services_snapshot(
    const DakPlatformProvidersV1 *providers,
    DakPlatformSnapshotV1 *snapshot
) {
    uint64_t metrics[6] = {0};
    if (providers->services == NULL) return DAK_PLATFORM_PROVIDER_UNAVAILABLE;
    if (dak_service_registry_snapshot(providers->services, metrics) != DAK_SERVICE_OK) {
        return DAK_PLATFORM_INVALID_PROVIDER_STATE;
    }
    snapshot_reset(snapshot, DAK_PLATFORM_DOMAIN_SERVICES, providers->generation, 6u);
    memcpy(snapshot->metrics, metrics, sizeof(metrics));
    return DAK_PLATFORM_OK;
}

static DakPlatformStatusV1 read_configuration_snapshot(
    const DakPlatformProvidersV1 *providers,
    DakPlatformSnapshotV1 *snapshot
) {
    uint64_t metrics[6] = {0};
    if (providers->configuration == NULL) return DAK_PLATFORM_PROVIDER_UNAVAILABLE;
    if (dak_config_store_snapshot(providers->configuration, metrics) != DAK_CONFIG_OK) {
        return DAK_PLATFORM_INVALID_PROVIDER_STATE;
    }
    snapshot_reset(
        snapshot, DAK_PLATFORM_DOMAIN_CONFIGURATION, providers->generation, 6u);
    memcpy(snapshot->metrics, metrics, sizeof(metrics));
    return DAK_PLATFORM_OK;
}

DakPlatformStatusV1 dak_platform_provider_read_snapshot(
    const DakPlatformProvidersV1 *providers,
    DakPlatformDomainV1 domain,
    DakPlatformSnapshotV1 *snapshot
) {
    DakPlatformStatusV1 status;

    if (snapshot == NULL) return DAK_PLATFORM_INVALID_ARGUMENT;
    memset(snapshot, 0, sizeof(*snapshot));
    status = dak_platform_provider_validate(providers);
    if (status != DAK_PLATFORM_OK) return status;

    if (providers->lock != NULL) providers->lock(providers->lock_context);
    switch (domain) {
    case DAK_PLATFORM_DOMAIN_BOOT:
        status = read_boot_snapshot(providers, snapshot);
        break;
    case DAK_PLATFORM_DOMAIN_MEMORY:
        status = read_memory_snapshot(providers, snapshot);
        break;
    case DAK_PLATFORM_DOMAIN_NETWORK:
        status = read_network_snapshot(providers, snapshot);
        break;
    case DAK_PLATFORM_DOMAIN_SERVICES:
        status = read_services_snapshot(providers, snapshot);
        break;
    case DAK_PLATFORM_DOMAIN_CONFIGURATION:
        status = read_configuration_snapshot(providers, snapshot);
        break;
    default:
        status = DAK_PLATFORM_UNSUPPORTED_DOMAIN;
        break;
    }
    if (providers->unlock != NULL) providers->unlock(providers->lock_context);

    if (status != DAK_PLATFORM_OK) {
        memset(snapshot, 0, sizeof(*snapshot));
        return status;
    }
    status = dak_platform_snapshot_validate(snapshot);
    if (status != DAK_PLATFORM_OK) {
        memset(snapshot, 0, sizeof(*snapshot));
    }
    return status;
}
