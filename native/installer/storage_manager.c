#include "dak/installer/installer.h"

#include <string.h>

dak_installer_status dak_installer_storage_snapshot(
    const dak_installer_storage_provider *provider,
    dak_installer_disk *disks,
    size_t capacity,
    size_t *written
) {
    dak_installer_status status;
    dak_installer_inventory inventory;

    if (written == NULL || provider == NULL || provider->enumerate == NULL ||
        (capacity != 0u && disks == NULL)) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }
    *written = 0u;
    status = provider->enumerate(provider->context, disks, capacity, written);
    if (status != DAK_INSTALLER_OK) {
        *written = 0u;
        return status;
    }
    if (*written > capacity) {
        *written = 0u;
        return DAK_INSTALLER_BACKEND_FAILED;
    }
    inventory.disks = disks;
    inventory.disk_count = *written;
    return dak_installer_inventory_validate(&inventory);
}

const dak_installer_disk *dak_installer_storage_find(
    const dak_installer_inventory *inventory,
    const char *stable_id
) {
    size_t index;
    if (inventory == NULL || stable_id == NULL || stable_id[0] == '\0' ||
        (inventory->disk_count != 0u && inventory->disks == NULL)) {
        return NULL;
    }
    for (index = 0u; index < inventory->disk_count; ++index) {
        if (inventory->disks[index].stable_id[0] != '\0' &&
            strcmp(inventory->disks[index].stable_id, stable_id) == 0) {
            return &inventory->disks[index];
        }
    }
    return NULL;
}
