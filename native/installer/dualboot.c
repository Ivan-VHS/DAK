#include "dak/installer/dualboot.h"

#include <stdio.h>
#include <string.h>

static bool text_valid(const char *value, size_t capacity) {
    return value != NULL && capacity > 0u &&
           memchr(value, '\0', capacity) != NULL && value[0] != '\0';
}

static bool copy_text(char *destination, size_t capacity, const char *source) {
    const size_t length = source != NULL ? strlen(source) : 0u;
    if (destination == NULL || source == NULL || length == 0u ||
        length >= capacity) {
        return false;
    }
    memcpy(destination, source, length + 1u);
    return true;
}

static bool digest_valid(const char *digest) {
    size_t index;
    if (!text_valid(digest, DAK_DUALBOOT_DIGEST_BYTES) || strlen(digest) != 64u) {
        return false;
    }
    for (index = 0u; index < 64u; ++index) {
        const char value = digest[index];
        if (!((value >= '0' && value <= '9') ||
              (value >= 'a' && value <= 'f') ||
              (value >= 'A' && value <= 'F'))) {
            return false;
        }
    }
    return true;
}

static bool add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) {
        return false;
    }
    *result = left + right;
    return true;
}

static uint64_t alignment_lbas(uint32_t sector_bytes) {
    if (sector_bytes == 0u) {
        return 0u;
    }
    return DAK_DUALBOOT_ALIGNMENT_BYTES / (uint64_t)sector_bytes;
}

static bool disk_valid(const dak_dualboot_disk *disk) {
    uint64_t total_lbas;
    size_t index;
    size_t other;

    if (disk == NULL || !text_valid(disk->stable_id, sizeof(disk->stable_id)) ||
        memchr(disk->model, '\0', sizeof(disk->model)) == NULL ||
        disk->total_bytes == 0u ||
        (disk->logical_sector_bytes != 512u &&
         disk->logical_sector_bytes != 4096u) ||
        disk->total_bytes % (uint64_t)disk->logical_sector_bytes != 0u ||
        disk->partition_map_generation == 0u ||
        (disk->table != DAK_DUALBOOT_TABLE_GPT &&
         disk->table != DAK_DUALBOOT_TABLE_MBR) ||
        (disk->firmware != DAK_DUALBOOT_FIRMWARE_UEFI &&
         disk->firmware != DAK_DUALBOOT_FIRMWARE_BIOS) ||
        disk->partition_count > DAK_DUALBOOT_MAX_PARTITIONS ||
        disk->free_extent_count > DAK_DUALBOOT_MAX_EXTENTS ||
        disk->existing_os_count > DAK_DUALBOOT_MAX_OS ||
        (disk->partition_count != 0u && disk->partitions == NULL) ||
        (disk->free_extent_count != 0u && disk->free_extents == NULL) ||
        (disk->existing_os_count != 0u && disk->existing_os == NULL)) {
        return false;
    }

    total_lbas = disk->total_bytes / (uint64_t)disk->logical_sector_bytes;
    for (index = 0u; index < disk->partition_count; ++index) {
        const dak_dualboot_partition *part = &disk->partitions[index];
        uint64_t end;
        if (!text_valid(part->stable_id, sizeof(part->stable_id)) ||
            part->sector_count == 0u || part->first_lba >= total_lbas ||
            !add_u64(part->first_lba, part->sector_count, &end) ||
            end > total_lbas ||
            part->kind < DAK_DUALBOOT_PARTITION_DATA ||
            part->kind > DAK_DUALBOOT_PARTITION_RESERVED) {
            return false;
        }
        for (other = 0u; other < index; ++other) {
            const dak_dualboot_partition *prior = &disk->partitions[other];
            uint64_t prior_end;
            if (strcmp(part->stable_id, prior->stable_id) == 0 ||
                !add_u64(prior->first_lba, prior->sector_count, &prior_end) ||
                (part->first_lba < prior_end && prior->first_lba < end)) {
                return false;
            }
        }
    }

    for (index = 0u; index < disk->free_extent_count; ++index) {
        const dak_dualboot_extent *extent = &disk->free_extents[index];
        uint64_t end;
        if (!text_valid(extent->stable_id, sizeof(extent->stable_id)) ||
            extent->sector_count == 0u || extent->first_lba >= total_lbas ||
            !add_u64(extent->first_lba, extent->sector_count, &end) ||
            end > total_lbas) {
            return false;
        }
        for (other = 0u; other < index; ++other) {
            const dak_dualboot_extent *prior = &disk->free_extents[other];
            uint64_t prior_end;
            if (strcmp(extent->stable_id, prior->stable_id) == 0 ||
                !add_u64(prior->first_lba, prior->sector_count, &prior_end) ||
                (extent->first_lba < prior_end && prior->first_lba < end)) {
                return false;
            }
        }
    }

    for (index = 0u; index < disk->existing_os_count; ++index) {
        const dak_dualboot_os *os = &disk->existing_os[index];
        bool partition_found = false;
        if (!text_valid(os->stable_id, sizeof(os->stable_id)) ||
            !text_valid(os->display_name, sizeof(os->display_name)) ||
            !text_valid(os->partition_id, sizeof(os->partition_id)) ||
            !text_valid(os->bootloader_path, sizeof(os->bootloader_path)) ||
            os->kind < DAK_DUALBOOT_OS_WINDOWS ||
            os->kind > DAK_DUALBOOT_OS_OTHER) {
            return false;
        }
        for (other = 0u; other < disk->partition_count; ++other) {
            if (strcmp(os->partition_id, disk->partitions[other].stable_id) == 0) {
                partition_found = true;
                break;
            }
        }
        if (!partition_found) {
            return false;
        }
        for (other = 0u; other < index; ++other) {
            if (strcmp(os->stable_id, disk->existing_os[other].stable_id) == 0) {
                return false;
            }
        }
    }
    return true;
}

static const dak_dualboot_extent *find_extent(
    const dak_dualboot_disk *disk, const char *extent_id
) {
    size_t index;
    for (index = 0u; index < disk->free_extent_count; ++index) {
        if (strcmp(disk->free_extents[index].stable_id, extent_id) == 0) {
            return &disk->free_extents[index];
        }
    }
    return NULL;
}

static bool extent_valid(
    const dak_dualboot_disk *disk, const dak_dualboot_extent *extent
) {
    const uint64_t total_lbas = disk->total_bytes / disk->logical_sector_bytes;
    const uint64_t align = alignment_lbas(disk->logical_sector_bytes);
    uint64_t end;
    size_t index;

    if (extent == NULL || !text_valid(extent->stable_id, sizeof(extent->stable_id)) ||
        align == 0u || extent->sector_count == 0u ||
        extent->first_lba % align != 0u || extent->sector_count % align != 0u ||
        extent->sector_count > total_lbas || extent->first_lba >= total_lbas ||
        !add_u64(extent->first_lba, extent->sector_count, &end) ||
        end > total_lbas ||
        extent->sector_count < (DAK_DUALBOOT_MIN_ROOT_BYTES / disk->logical_sector_bytes)) {
        return false;
    }
    for (index = 0u; index < disk->partition_count; ++index) {
        const dak_dualboot_partition *part = &disk->partitions[index];
        const uint64_t part_end = part->first_lba + part->sector_count;
        if (extent->first_lba < part_end && part->first_lba < end) {
            return false;
        }
    }
    return true;
}

static bool firmware_layout_supported(const dak_dualboot_disk *disk) {
    size_t index;
    if (disk->firmware == DAK_DUALBOOT_FIRMWARE_UEFI) {
        if (disk->table != DAK_DUALBOOT_TABLE_GPT) {
            return false;
        }
        for (index = 0u; index < disk->partition_count; ++index) {
            if (disk->partitions[index].kind == DAK_DUALBOOT_PARTITION_ESP) {
                return true;
            }
        }
        return false;
    }

    if (disk->table == DAK_DUALBOOT_TABLE_MBR) {
        return true;
    }
    if (disk->table == DAK_DUALBOOT_TABLE_GPT && disk->legacy_bios_embedding_ready) {
        for (index = 0u; index < disk->partition_count; ++index) {
            if (disk->partitions[index].kind == DAK_DUALBOOT_PARTITION_BIOS_BOOT) {
                return true;
            }
        }
    }
    return false;
}

static bool existing_os_valid(const dak_dualboot_disk *disk) {
    size_t index;
    for (index = 0u; index < disk->existing_os_count; ++index) {
        if (disk->existing_os[index].bootable) {
            return true;
        }
    }
    return false;
}

static bool expected_confirmation(
    char *buffer, size_t capacity, const dak_dualboot_disk *disk,
    const dak_dualboot_extent *extent
) {
    const int count = snprintf(buffer, capacity, "INSTALL %s %s",
                               disk->stable_id, extent->stable_id);
    return count > 0 && (size_t)count < capacity;
}

dak_dualboot_status dak_dualboot_build_plan(
    const dak_dualboot_disk *disk,
    const char *selected_extent_id,
    const char *installer_source_disk_id,
    const char *backup_destination_id,
    const dak_dualboot_image *image,
    bool layout_reviewed,
    bool explicit_consent,
    const char *typed_confirmation,
    dak_dualboot_plan *plan
) {
    const dak_dualboot_extent *extent;
    char expected[DAK_DUALBOOT_CONFIRMATION_BYTES];
    size_t index;

    if (plan == NULL || !text_valid(selected_extent_id, DAK_DUALBOOT_ID_BYTES) ||
        !text_valid(installer_source_disk_id, DAK_DUALBOOT_ID_BYTES) ||
        !text_valid(backup_destination_id, DAK_DUALBOOT_ID_BYTES) ||
        image == NULL || !text_valid(image->image_id, sizeof(image->image_id)) ||
        !text_valid(image->architecture, sizeof(image->architecture)) ||
        !digest_valid(image->sha256)) {
        return DAK_DUALBOOT_INVALID_ARGUMENT;
    }
    if (!disk_valid(disk)) {
        return DAK_DUALBOOT_INVALID_DISK;
    }
    if (disk->installer_source || disk->read_only || disk->removable ||
        strcmp(disk->stable_id, installer_source_disk_id) == 0 ||
        strcmp(disk->stable_id, backup_destination_id) == 0 ||
        strcmp(installer_source_disk_id, backup_destination_id) == 0) {
        return DAK_DUALBOOT_INVALID_DISK;
    }
    if (strcmp(image->architecture, "x86_64") != 0 || !image->signature_verified) {
        return DAK_DUALBOOT_UNTRUSTED_IMAGE;
    }
    if (!firmware_layout_supported(disk)) {
        return DAK_DUALBOOT_UNSUPPORTED_FIRMWARE;
    }
    if (!existing_os_valid(disk)) {
        return DAK_DUALBOOT_NO_EXISTING_OS;
    }

    extent = find_extent(disk, selected_extent_id);
    if (extent == NULL) {
        return DAK_DUALBOOT_EXTENT_NOT_FOUND;
    }
    if (!extent_valid(disk, extent)) {
        return extent->sector_count <
            (DAK_DUALBOOT_MIN_ROOT_BYTES / disk->logical_sector_bytes)
            ? DAK_DUALBOOT_INSUFFICIENT_SPACE : DAK_DUALBOOT_EXTENT_UNSAFE;
    }
    if (!expected_confirmation(expected, sizeof(expected), disk, extent)) {
        return DAK_DUALBOOT_INVALID_ARGUMENT;
    }

    memset(plan, 0, sizeof(*plan));
    if (!copy_text(plan->target_disk_id, sizeof(plan->target_disk_id), disk->stable_id) ||
        !copy_text(plan->selected_extent_id, sizeof(plan->selected_extent_id), extent->stable_id) ||
        !copy_text(plan->backup_destination_id, sizeof(plan->backup_destination_id), backup_destination_id) ||
        !copy_text(plan->installer_source_disk_id, sizeof(plan->installer_source_disk_id), installer_source_disk_id) ||
        !copy_text(plan->image_id, sizeof(plan->image_id), image->image_id)) {
        return DAK_DUALBOOT_INVALID_ARGUMENT;
    }
    plan->partition_map_generation = disk->partition_map_generation;
    plan->disk_total_lbas = disk->total_bytes / disk->logical_sector_bytes;
    plan->first_lba = extent->first_lba;
    plan->sector_count = extent->sector_count;
    plan->logical_sector_bytes = disk->logical_sector_bytes;
    plan->firmware = disk->firmware;
    plan->table = disk->table;
    plan->image_signature_verified = image->signature_verified;
    plan->layout_reviewed = layout_reviewed;
    plan->explicit_consent = explicit_consent;
    plan->boot_menu_count = 0u;
    for (index = 0u; index < disk->existing_os_count; ++index) {
        if (disk->existing_os[index].bootable) {
            plan->boot_menu[plan->boot_menu_count++] = disk->existing_os[index];
        }
    }
    plan->operations[0] = DAK_DUALBOOT_OP_BACKUP_PARTITION_MAP;
    plan->operations[1] = DAK_DUALBOOT_OP_BACKUP_BOOTLOADER;
    plan->operations[2] = DAK_DUALBOOT_OP_CREATE_ONE_PARTITION;
    plan->operations[3] = DAK_DUALBOOT_OP_FORMAT_NEW_PARTITION;
    plan->operations[4] = DAK_DUALBOOT_OP_COPY_DUCK_OS;
    plan->operations[5] = DAK_DUALBOOT_OP_ADD_DUCK_BOOT_ENTRY;
    plan->operations[6] = DAK_DUALBOOT_OP_VERIFY_EXISTING_BOOT_ENTRIES;
    plan->operation_count = 7u;

    if (typed_confirmation != NULL && typed_confirmation[0] != '\0') {
        if (strlen(typed_confirmation) >= sizeof(plan->confirmation)) {
            return DAK_DUALBOOT_CONFIRMATION_MISMATCH;
        }
        (void)copy_text(plan->confirmation, sizeof(plan->confirmation), typed_confirmation);
    }
    if (layout_reviewed && !explicit_consent) {
        return DAK_DUALBOOT_CONSENT_REQUIRED;
    }
    if (!layout_reviewed) {
        return DAK_DUALBOOT_OK;
    }
    if (!explicit_consent) {
        return DAK_DUALBOOT_CONSENT_REQUIRED;
    }
    if (typed_confirmation == NULL || strcmp(expected, typed_confirmation) != 0) {
        return DAK_DUALBOOT_CONFIRMATION_MISMATCH;
    }
    (void)copy_text(plan->confirmation, sizeof(plan->confirmation), expected);
    return DAK_DUALBOOT_OK;
}

dak_dualboot_status dak_dualboot_validate_plan(const dak_dualboot_plan *plan) {
    char expected[DAK_DUALBOOT_CONFIRMATION_BYTES];
    int count;
    size_t index;

    if (plan == NULL ||
        !text_valid(plan->target_disk_id, sizeof(plan->target_disk_id)) ||
        !text_valid(plan->selected_extent_id, sizeof(plan->selected_extent_id)) ||
        !text_valid(plan->backup_destination_id, sizeof(plan->backup_destination_id)) ||
        !text_valid(plan->installer_source_disk_id, sizeof(plan->installer_source_disk_id)) ||
        !text_valid(plan->image_id, sizeof(plan->image_id)) ||
        plan->partition_map_generation == 0u ||
        (plan->logical_sector_bytes != 512u && plan->logical_sector_bytes != 4096u) ||
        plan->disk_total_lbas == 0u || plan->sector_count == 0u ||
        plan->first_lba % alignment_lbas(plan->logical_sector_bytes) != 0u ||
        plan->sector_count % alignment_lbas(plan->logical_sector_bytes) != 0u ||
        plan->first_lba >= plan->disk_total_lbas ||
        plan->sector_count > plan->disk_total_lbas - plan->first_lba ||
        plan->sector_count < DAK_DUALBOOT_MIN_ROOT_BYTES / plan->logical_sector_bytes ||
        strcmp(plan->target_disk_id, plan->backup_destination_id) == 0 ||
        strcmp(plan->target_disk_id, plan->installer_source_disk_id) == 0 ||
        strcmp(plan->backup_destination_id, plan->installer_source_disk_id) == 0 ||
        plan->boot_menu_count == 0u ||
        plan->boot_menu_count > DAK_DUALBOOT_MAX_OS ||
        plan->operation_count != 7u || !plan->image_signature_verified) {
        return DAK_DUALBOOT_INVALID_ARGUMENT;
    }
    if (!plan->layout_reviewed) {
        return DAK_DUALBOOT_REVIEW_REQUIRED;
    }
    if (!plan->explicit_consent) {
        return DAK_DUALBOOT_CONSENT_REQUIRED;
    }
    count = snprintf(expected, sizeof(expected), "INSTALL %s %s",
                     plan->target_disk_id, plan->selected_extent_id);
    if (count < 0 || (size_t)count >= sizeof(expected) ||
        strcmp(expected, plan->confirmation) != 0) {
        return DAK_DUALBOOT_CONFIRMATION_MISMATCH;
    }
    if ((plan->firmware != DAK_DUALBOOT_FIRMWARE_UEFI &&
         plan->firmware != DAK_DUALBOOT_FIRMWARE_BIOS) ||
        (plan->table != DAK_DUALBOOT_TABLE_GPT &&
         plan->table != DAK_DUALBOOT_TABLE_MBR) ||
        (plan->firmware == DAK_DUALBOOT_FIRMWARE_UEFI &&
         plan->table != DAK_DUALBOOT_TABLE_GPT)) {
        return DAK_DUALBOOT_UNSUPPORTED_FIRMWARE;
    }
    if (plan->operations[0] != DAK_DUALBOOT_OP_BACKUP_PARTITION_MAP ||
        plan->operations[1] != DAK_DUALBOOT_OP_BACKUP_BOOTLOADER ||
        plan->operations[2] != DAK_DUALBOOT_OP_CREATE_ONE_PARTITION ||
        plan->operations[3] != DAK_DUALBOOT_OP_FORMAT_NEW_PARTITION ||
        plan->operations[4] != DAK_DUALBOOT_OP_COPY_DUCK_OS ||
        plan->operations[5] != DAK_DUALBOOT_OP_ADD_DUCK_BOOT_ENTRY ||
        plan->operations[6] != DAK_DUALBOOT_OP_VERIFY_EXISTING_BOOT_ENTRIES) {
        return DAK_DUALBOOT_INVALID_ARGUMENT;
    }
    for (index = 0u; index < plan->boot_menu_count; ++index) {
        const dak_dualboot_os *os = &plan->boot_menu[index];
        if (!text_valid(os->stable_id, sizeof(os->stable_id)) ||
            !text_valid(os->display_name, sizeof(os->display_name)) ||
            !text_valid(os->partition_id, sizeof(os->partition_id)) ||
            !text_valid(os->bootloader_path, sizeof(os->bootloader_path)) ||
            !os->bootable) {
            return DAK_DUALBOOT_INVALID_PARTITION_MAP;
        }
    }
    return DAK_DUALBOOT_OK;
}

static bool backend_complete(const dak_dualboot_backend *backend) {
    return backend != NULL && backend->verify_signed_image != NULL &&
        backend->revalidate_snapshot != NULL &&
        backend->backup_partition_map != NULL &&
        backend->verify_partition_map_backup != NULL &&
        backend->backup_bootloader != NULL &&
        backend->verify_bootloader_backup != NULL &&
        backend->create_partition_in_extent != NULL &&
        backend->verify_created_partition != NULL &&
        backend->format_new_partition_only != NULL &&
        backend->copy_image_to_new_partition != NULL &&
        backend->verify_new_partition_image != NULL &&
        backend->install_duck_boot_entry_preserving_existing != NULL &&
        backend->verify_boot_menu_preserves_existing != NULL &&
        backend->restore_bootloader_backup != NULL &&
        backend->verify_bootloader_restored != NULL &&
        backend->remove_created_partition_only != NULL &&
        backend->verify_created_partition_removed != NULL;
}

static bool run_rollback(
    const dak_dualboot_plan *plan,
    const dak_dualboot_backend *backend,
    const char *partition_id,
    dak_dualboot_result *result
) {
    bool success = true;
    if (result->boot_entry_write_attempted) {
        if (backend->restore_bootloader_backup(backend->context, plan) != DAK_DUALBOOT_OK ||
            backend->verify_bootloader_restored(backend->context, plan) != DAK_DUALBOOT_OK) {
            success = false;
        } else {
            result->bootloader_restored = true;
        }
    }
    if (result->new_partition_created) {
        if (backend->remove_created_partition_only(backend->context, plan, partition_id) != DAK_DUALBOOT_OK ||
            backend->verify_created_partition_removed(backend->context, plan, partition_id) != DAK_DUALBOOT_OK) {
            success = false;
        } else {
            result->new_partition_removed = true;
        }
    }
    return success;
}

dak_dualboot_result dak_dualboot_execute(
    const dak_dualboot_plan *plan,
    const dak_dualboot_backend *backend
) {
    dak_dualboot_result result;
    char partition_id[DAK_DUALBOOT_ID_BYTES] = {0};
    dak_dualboot_status status;

    memset(&result, 0, sizeof(result));
    result.status = dak_dualboot_validate_plan(plan);
    if (result.status != DAK_DUALBOOT_OK) {
        return result;
    }
    if (!backend_complete(backend)) {
        result.status = DAK_DUALBOOT_BACKEND_UNAVAILABLE;
        return result;
    }

    status = backend->verify_signed_image(backend->context, plan->image_id);
    if (status != DAK_DUALBOOT_OK) {
        result.status = DAK_DUALBOOT_UNTRUSTED_IMAGE;
        return result;
    }

    status = backend->revalidate_snapshot(backend->context, plan);
    if (status != DAK_DUALBOOT_OK) {
        result.status = status == DAK_DUALBOOT_IDENTITY_CHANGED
            ? status : DAK_DUALBOOT_BACKEND_FAILED;
        return result;
    }

    status = backend->backup_partition_map(backend->context, plan);
    if (status == DAK_DUALBOOT_OK) {
        status = backend->verify_partition_map_backup(backend->context, plan);
    }
    if (status != DAK_DUALBOOT_OK) {
        result.status = DAK_DUALBOOT_BACKUP_REQUIRED;
        return result;
    }
    result.partition_map_backup_verified = true;

    status = backend->backup_bootloader(backend->context, plan);
    if (status == DAK_DUALBOOT_OK) {
        status = backend->verify_bootloader_backup(backend->context, plan);
    }
    if (status != DAK_DUALBOOT_OK) {
        result.status = DAK_DUALBOOT_BACKUP_REQUIRED;
        return result;
    }
    result.bootloader_backup_verified = true;

    status = backend->create_partition_in_extent(
        backend->context, plan, partition_id, sizeof(partition_id));
    if (status == DAK_DUALBOOT_OK) {
        result.new_partition_created = true;
        if (!text_valid(partition_id, sizeof(partition_id))) {
            result.status = DAK_DUALBOOT_RECOVERY_REQUIRED;
            return result;
        }
        status = backend->verify_created_partition(backend->context, plan, partition_id);
    }
    if (status == DAK_DUALBOOT_OK) {
        status = backend->format_new_partition_only(backend->context, plan, partition_id);
    }
    if (status == DAK_DUALBOOT_OK) {
        status = backend->copy_image_to_new_partition(backend->context, plan, partition_id);
    }
    if (status == DAK_DUALBOOT_OK) {
        status = backend->verify_new_partition_image(backend->context, plan, partition_id);
    }
    if (status == DAK_DUALBOOT_OK) {
        result.boot_entry_write_attempted = true;
        status = backend->install_duck_boot_entry_preserving_existing(
            backend->context, plan, partition_id, plan->boot_menu,
            plan->boot_menu_count);
    }
    if (status == DAK_DUALBOOT_OK) {
        status = backend->verify_boot_menu_preserves_existing(
            backend->context, plan, partition_id, plan->boot_menu,
            plan->boot_menu_count);
    }
    if (status == DAK_DUALBOOT_OK) {
        result.status = DAK_DUALBOOT_OK;
        return result;
    }

    result.status = run_rollback(plan, backend, partition_id, &result)
        ? DAK_DUALBOOT_ROLLED_BACK : DAK_DUALBOOT_RECOVERY_REQUIRED;
    return result;
}

const char *dak_dualboot_status_name(dak_dualboot_status status) {
    switch (status) {
        case DAK_DUALBOOT_OK: return "ok";
        case DAK_DUALBOOT_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_DUALBOOT_INVALID_DISK: return "invalid-disk";
        case DAK_DUALBOOT_INVALID_PARTITION_MAP: return "invalid-partition-map";
        case DAK_DUALBOOT_EXTENT_NOT_FOUND: return "extent-not-found";
        case DAK_DUALBOOT_EXTENT_UNSAFE: return "extent-unsafe";
        case DAK_DUALBOOT_INSUFFICIENT_SPACE: return "insufficient-space";
        case DAK_DUALBOOT_NO_EXISTING_OS: return "no-existing-os";
        case DAK_DUALBOOT_UNSUPPORTED_FIRMWARE: return "unsupported-firmware";
        case DAK_DUALBOOT_UNTRUSTED_IMAGE: return "untrusted-image";
        case DAK_DUALBOOT_BACKUP_REQUIRED: return "backup-required";
        case DAK_DUALBOOT_REVIEW_REQUIRED: return "review-required";
        case DAK_DUALBOOT_CONSENT_REQUIRED: return "consent-required";
        case DAK_DUALBOOT_CONFIRMATION_MISMATCH: return "confirmation-mismatch";
        case DAK_DUALBOOT_IDENTITY_CHANGED: return "identity-changed";
        case DAK_DUALBOOT_BACKEND_UNAVAILABLE: return "backend-unavailable";
        case DAK_DUALBOOT_BACKEND_FAILED: return "backend-failed";
        case DAK_DUALBOOT_ROLLED_BACK: return "rolled-back";
        case DAK_DUALBOOT_RECOVERY_REQUIRED: return "recovery-required";
        default: return "unknown";
    }
}

const char *dak_dualboot_operation_name(dak_dualboot_operation operation) {
    switch (operation) {
        case DAK_DUALBOOT_OP_BACKUP_PARTITION_MAP: return "Back up GPT/MBR partition map";
        case DAK_DUALBOOT_OP_BACKUP_BOOTLOADER: return "Back up current bootloader and entries";
        case DAK_DUALBOOT_OP_CREATE_ONE_PARTITION: return "Add one partition in selected free space";
        case DAK_DUALBOOT_OP_FORMAT_NEW_PARTITION: return "Format only the newly created Duck partition";
        case DAK_DUALBOOT_OP_COPY_DUCK_OS: return "Copy signed Duck OS image";
        case DAK_DUALBOOT_OP_ADD_DUCK_BOOT_ENTRY: return "Add Duck boot entry; keep existing entries";
        case DAK_DUALBOOT_OP_VERIFY_EXISTING_BOOT_ENTRIES: return "Verify existing OS boot entries remain available";
        default: return "Unknown operation";
    }
}
