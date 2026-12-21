#include "dak/installer/installer.h"

#include <string.h>

#define DAK_INSTALLER_ALIGNMENT_BYTES UINT64_C(1048576)
#define DAK_INSTALLER_EFI_BYTES (UINT64_C(512) * 1024u * 1024u)
#define DAK_INSTALLER_BIOS_BOOT_BYTES (UINT64_C(2) * 1024u * 1024u)
#define DAK_INSTALLER_SYSTEM_BYTES (UINT64_C(4) * 1024u * 1024u * 1024u)
#define DAK_INSTALLER_RECOVERY_BYTES (UINT64_C(2) * 1024u * 1024u * 1024u)
#define DAK_INSTALLER_USERDATA_MIN_BYTES (UINT64_C(1) * 1024u * 1024u * 1024u)
#define DAK_INSTALLER_GPT_RESERVED_LBAS UINT64_C(34)

static bool has_terminated_text(const char *value, size_t capacity) {
    return value != NULL && memchr(value, '\0', capacity) != NULL &&
           value[0] != '\0';
}

static bool add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) {
        return false;
    }
    *result = left + right;
    return true;
}

static bool multiply_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || (right != 0u && left > UINT64_MAX / right)) {
        return false;
    }
    *result = left * right;
    return true;
}

static bool digest_is_sha256(const char digest[DAK_INSTALLER_DIGEST_BYTES]) {
    size_t index;
    if (digest == NULL ||
        memchr(digest, '\0', DAK_INSTALLER_DIGEST_BYTES) == NULL ||
        strlen(digest) != 64u) {
        return false;
    }
    for (index = 0u; index < 64u; ++index) {
        const char c = digest[index];
        if (!((c >= '0' && c <= '9') ||
              (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F'))) {
            return false;
        }
    }
    return true;
}

static uint64_t sectors_per_alignment(uint32_t sector_bytes) {
    return DAK_INSTALLER_ALIGNMENT_BYTES / (uint64_t)sector_bytes;
}

static bool bytes_to_sectors(
    uint64_t bytes, uint32_t sector_bytes, uint64_t *sectors
) {
    if (sectors == NULL || sector_bytes == 0u ||
        bytes % (uint64_t)sector_bytes != 0u) {
        return false;
    }
    *sectors = bytes / (uint64_t)sector_bytes;
    return true;
}

static bool align_lba_up(
    uint64_t value, uint64_t alignment, uint64_t *result
) {
    uint64_t adjusted;
    if (alignment == 0u || result == NULL ||
        !add_u64(value, alignment - 1u, &adjusted)) {
        return false;
    }
    *result = (adjusted / alignment) * alignment;
    return true;
}

static uint64_t align_lba_down(uint64_t value, uint64_t alignment) {
    return alignment == 0u ? 0u : (value / alignment) * alignment;
}

static bool append_partition(
    dak_installer_layout *layout,
    const char *id,
    dak_installer_partition_kind kind,
    uint64_t first_lba,
    uint64_t sector_count
) {
    dak_installer_partition *partition;
    size_t id_length;
    if (layout == NULL || id == NULL || sector_count == 0u ||
        layout->partitions == NULL ||
        layout->partition_count >= layout->partition_capacity) {
        return false;
    }
    id_length = strlen(id);
    if (id_length == 0u || id_length >= DAK_INSTALLER_PARTITION_ID_BYTES) {
        return false;
    }
    partition = &layout->partitions[layout->partition_count];
    memset(partition, 0, sizeof(*partition));
    memcpy(partition->id, id, id_length + 1u);
    partition->kind = kind;
    partition->first_lba = first_lba;
    partition->sector_count = sector_count;
    ++layout->partition_count;
    return true;
}

dak_installer_status dak_installer_disk_validate(
    const dak_installer_disk *disk
) {
    if (disk == NULL ||
        !has_terminated_text(disk->stable_id, sizeof(disk->stable_id)) ||
        memchr(disk->model, '\0', sizeof(disk->model)) == NULL ||
        disk->total_bytes == 0u ||
        (disk->logical_sector_bytes != 512u &&
         disk->logical_sector_bytes != 4096u) ||
        disk->total_bytes % (uint64_t)disk->logical_sector_bytes != 0u) {
        return DAK_INSTALLER_INVALID_DISK;
    }
    return DAK_INSTALLER_OK;
}

bool dak_installer_disk_is_eligible(const dak_installer_disk *disk) {
    if (dak_installer_disk_validate(disk) != DAK_INSTALLER_OK) {
        return false;
    }
    return !disk->read_only && !disk->boot_media &&
           !disk->has_mounted_filesystems &&
           !disk->contains_running_system;
}

dak_installer_status dak_installer_inventory_validate(
    const dak_installer_inventory *inventory
) {
    size_t i;
    size_t j;
    if (inventory == NULL ||
        (inventory->disk_count != 0u && inventory->disks == NULL)) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }
    for (i = 0u; i < inventory->disk_count; ++i) {
        const dak_installer_status status =
            dak_installer_disk_validate(&inventory->disks[i]);
        if (status != DAK_INSTALLER_OK) {
            return status;
        }
        for (j = i + 1u; j < inventory->disk_count; ++j) {
            if (strcmp(inventory->disks[i].stable_id,
                       inventory->disks[j].stable_id) == 0) {
                return DAK_INSTALLER_DUPLICATE_DISK;
            }
        }
    }
    return DAK_INSTALLER_OK;
}

dak_installer_status dak_installer_build_layout(
    const dak_installer_disk *disk,
    dak_installer_firmware firmware,
    dak_installer_partition *partitions,
    size_t partition_capacity,
    dak_installer_layout *layout
) {
    uint64_t total_lbas;
    uint64_t alignment_lbas;
    uint64_t cursor;
    uint64_t limit;
    uint64_t length;
    uint64_t start;
    uint64_t available;
    uint64_t bytes;
    dak_installer_partition_kind boot_kind;
    const char *boot_id;

    if (layout == NULL || partitions == NULL ||
        (firmware != DAK_INSTALLER_FIRMWARE_UEFI &&
         firmware != DAK_INSTALLER_FIRMWARE_BIOS)) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }
    if (dak_installer_disk_validate(disk) != DAK_INSTALLER_OK) {
        return DAK_INSTALLER_INVALID_DISK;
    }
    if (partition_capacity < 4u) {
        return DAK_INSTALLER_BUFFER_TOO_SMALL;
    }
    if (!bytes_to_sectors(disk->total_bytes, disk->logical_sector_bytes,
                          &total_lbas)) {
        return DAK_INSTALLER_INVALID_DISK;
    }

    alignment_lbas = sectors_per_alignment(disk->logical_sector_bytes);
    if (alignment_lbas == 0u ||
        total_lbas <= DAK_INSTALLER_GPT_RESERVED_LBAS + alignment_lbas) {
        return DAK_INSTALLER_INSUFFICIENT_CAPACITY;
    }

    memset(layout, 0, sizeof(*layout));
    layout->table = DAK_INSTALLER_TABLE_GPT;
    layout->firmware = firmware;
    layout->logical_sector_bytes = disk->logical_sector_bytes;
    layout->total_lbas = total_lbas;
    layout->partitions = partitions;
    layout->partition_capacity = partition_capacity;
    cursor = alignment_lbas;
    limit = total_lbas - DAK_INSTALLER_GPT_RESERVED_LBAS;

    if (firmware == DAK_INSTALLER_FIRMWARE_UEFI) {
        boot_kind = DAK_INSTALLER_PARTITION_EFI;
        boot_id = "efi";
        bytes = DAK_INSTALLER_EFI_BYTES;
    } else {
        boot_kind = DAK_INSTALLER_PARTITION_BIOS_BOOT;
        boot_id = "bios_boot";
        bytes = DAK_INSTALLER_BIOS_BOOT_BYTES;
    }

    if (!bytes_to_sectors(bytes, disk->logical_sector_bytes, &length) ||
        !align_lba_up(cursor, alignment_lbas, &start) ||
        !append_partition(layout, boot_id, boot_kind, start, length) ||
        !add_u64(start, length, &cursor)) {
        return DAK_INSTALLER_BUFFER_TOO_SMALL;
    }

    if (!bytes_to_sectors(DAK_INSTALLER_SYSTEM_BYTES,
                          disk->logical_sector_bytes, &length) ||
        !align_lba_up(cursor, alignment_lbas, &start) ||
        !append_partition(layout, "system_a",
                          DAK_INSTALLER_PARTITION_SYSTEM_A, start, length) ||
        !add_u64(start, length, &cursor)) {
        return DAK_INSTALLER_BUFFER_TOO_SMALL;
    }
    if (!align_lba_up(cursor, alignment_lbas, &start) ||
        !append_partition(layout, "system_b",
                          DAK_INSTALLER_PARTITION_SYSTEM_B, start, length) ||
        !add_u64(start, length, &cursor)) {
        return DAK_INSTALLER_BUFFER_TOO_SMALL;
    }

    if (!bytes_to_sectors(DAK_INSTALLER_RECOVERY_BYTES,
                          disk->logical_sector_bytes, &length) ||
        !align_lba_up(cursor, alignment_lbas, &start) ||
        !append_partition(layout, "recovery",
                          DAK_INSTALLER_PARTITION_RECOVERY, start, length) ||
        !add_u64(start, length, &cursor)) {
        return DAK_INSTALLER_BUFFER_TOO_SMALL;
    }

    if (cursor > limit) {
        layout->partition_count = 0u;
        return DAK_INSTALLER_INSUFFICIENT_CAPACITY;
    }

    available = align_lba_down(limit - cursor, alignment_lbas);
    if (layout->partition_capacity > layout->partition_count &&
        multiply_u64(available, disk->logical_sector_bytes, &bytes) &&
        bytes >= DAK_INSTALLER_USERDATA_MIN_BYTES) {
        if (!append_partition(layout, "userdata",
                              DAK_INSTALLER_PARTITION_USERDATA,
                              cursor, available)) {
            return DAK_INSTALLER_BUFFER_TOO_SMALL;
        }
    }

    return dak_installer_validate_layout(disk, layout);
}

dak_installer_status dak_installer_validate_layout(
    const dak_installer_disk *disk,
    const dak_installer_layout *layout
) {
    uint64_t total_lbas;
    uint64_t alignment_lbas;
    uint64_t previous_end = 0u;
    size_t i;
    unsigned efi_count = 0u;
    unsigned bios_count = 0u;
    unsigned system_a_count = 0u;
    unsigned system_b_count = 0u;
    unsigned recovery_count = 0u;
    unsigned userdata_count = 0u;

    if (dak_installer_disk_validate(disk) != DAK_INSTALLER_OK ||
        layout == NULL || layout->partitions == NULL ||
        layout->table != DAK_INSTALLER_TABLE_GPT ||
        (layout->firmware != DAK_INSTALLER_FIRMWARE_UEFI &&
         layout->firmware != DAK_INSTALLER_FIRMWARE_BIOS) ||
        layout->partition_count < 4u ||
        layout->partition_count > layout->partition_capacity ||
        layout->partition_count > 5u ||
        layout->logical_sector_bytes != disk->logical_sector_bytes) {
        return DAK_INSTALLER_INVALID_LAYOUT;
    }
    if (!bytes_to_sectors(disk->total_bytes, disk->logical_sector_bytes,
                          &total_lbas) ||
        layout->total_lbas != total_lbas) {
        return DAK_INSTALLER_INVALID_LAYOUT;
    }

    if (total_lbas <= DAK_INSTALLER_GPT_RESERVED_LBAS + 1u) {
        return DAK_INSTALLER_INVALID_LAYOUT;
    }
    alignment_lbas = sectors_per_alignment(disk->logical_sector_bytes);
    for (i = 0u; i < layout->partition_count; ++i) {
        const dak_installer_partition *part = &layout->partitions[i];
        uint64_t end_lba;
        size_t j;

        if (!has_terminated_text(part->id, sizeof(part->id)) ||
            part->sector_count == 0u ||
            part->first_lba < alignment_lbas ||
            part->first_lba % alignment_lbas != 0u ||
            part->sector_count % alignment_lbas != 0u ||
            !add_u64(part->first_lba, part->sector_count, &end_lba) ||
            end_lba > total_lbas - DAK_INSTALLER_GPT_RESERVED_LBAS ||
            part->first_lba < previous_end) {
            return DAK_INSTALLER_INVALID_LAYOUT;
        }

        {
            uint64_t partition_bytes;
            uint64_t minimum_bytes = 0u;
            if (!multiply_u64(part->sector_count, disk->logical_sector_bytes,
                              &partition_bytes)) {
                return DAK_INSTALLER_INVALID_LAYOUT;
            }
            switch (part->kind) {
                case DAK_INSTALLER_PARTITION_EFI:
                    minimum_bytes = DAK_INSTALLER_EFI_BYTES;
                    break;
                case DAK_INSTALLER_PARTITION_BIOS_BOOT:
                    minimum_bytes = DAK_INSTALLER_BIOS_BOOT_BYTES;
                    break;
                case DAK_INSTALLER_PARTITION_SYSTEM_A:
                case DAK_INSTALLER_PARTITION_SYSTEM_B:
                    minimum_bytes = DAK_INSTALLER_SYSTEM_BYTES;
                    break;
                case DAK_INSTALLER_PARTITION_RECOVERY:
                    minimum_bytes = DAK_INSTALLER_RECOVERY_BYTES;
                    break;
                case DAK_INSTALLER_PARTITION_USERDATA:
                    minimum_bytes = DAK_INSTALLER_USERDATA_MIN_BYTES;
                    break;
                default:
                    return DAK_INSTALLER_INVALID_LAYOUT;
            }
            if (partition_bytes < minimum_bytes) {
                return DAK_INSTALLER_INVALID_LAYOUT;
            }
        }

        for (j = i + 1u; j < layout->partition_count; ++j) {
            if (strcmp(part->id, layout->partitions[j].id) == 0 ||
                part->kind == layout->partitions[j].kind) {
                return DAK_INSTALLER_INVALID_LAYOUT;
            }
        }
        previous_end = end_lba;

        switch (part->kind) {
            case DAK_INSTALLER_PARTITION_EFI:
                if (strcmp(part->id, "efi") != 0) {
                    return DAK_INSTALLER_INVALID_LAYOUT;
                }
                ++efi_count;
                break;
            case DAK_INSTALLER_PARTITION_BIOS_BOOT:
                if (strcmp(part->id, "bios_boot") != 0) {
                    return DAK_INSTALLER_INVALID_LAYOUT;
                }
                ++bios_count;
                break;
            case DAK_INSTALLER_PARTITION_SYSTEM_A:
                if (strcmp(part->id, "system_a") != 0) {
                    return DAK_INSTALLER_INVALID_LAYOUT;
                }
                ++system_a_count;
                break;
            case DAK_INSTALLER_PARTITION_SYSTEM_B:
                if (strcmp(part->id, "system_b") != 0) {
                    return DAK_INSTALLER_INVALID_LAYOUT;
                }
                ++system_b_count;
                break;
            case DAK_INSTALLER_PARTITION_RECOVERY:
                if (strcmp(part->id, "recovery") != 0) {
                    return DAK_INSTALLER_INVALID_LAYOUT;
                }
                ++recovery_count;
                break;
            case DAK_INSTALLER_PARTITION_USERDATA:
                if (strcmp(part->id, "userdata") != 0) {
                    return DAK_INSTALLER_INVALID_LAYOUT;
                }
                ++userdata_count;
                break;
            default:
                return DAK_INSTALLER_INVALID_LAYOUT;
        }
    }

    if (system_a_count != 1u || system_b_count != 1u ||
        recovery_count != 1u || userdata_count > 1u) {
        return DAK_INSTALLER_INVALID_LAYOUT;
    }
    if (layout->firmware == DAK_INSTALLER_FIRMWARE_UEFI) {
        return (efi_count == 1u && bios_count == 0u)
            ? DAK_INSTALLER_OK : DAK_INSTALLER_INVALID_LAYOUT;
    }
    return (efi_count == 0u && bios_count == 1u)
        ? DAK_INSTALLER_OK : DAK_INSTALLER_INVALID_LAYOUT;
}

dak_installer_status dak_installer_preflight(
    const dak_installer_request *request
) {
    const dak_installer_disk *disk;
    const dak_installer_image *image;
    const dak_installer_layout *layout;
    size_t i;
    bool system_a_fits = false;
    bool system_b_fits = false;

    if (request == NULL || request->target == NULL ||
        request->image == NULL || request->layout == NULL) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }
    disk = request->target;
    image = request->image;
    layout = request->layout;

    if (dak_installer_disk_validate(disk) != DAK_INSTALLER_OK) {
        return DAK_INSTALLER_INVALID_DISK;
    }
    if (!dak_installer_disk_is_eligible(disk)) {
        return DAK_INSTALLER_DISK_UNAVAILABLE;
    }
    if (!has_terminated_text(image->image_id, sizeof(image->image_id)) ||
        !has_terminated_text(image->architecture, sizeof(image->architecture)) ||
        image->image_bytes == 0u ||
        !digest_is_sha256(image->sha256) ||
        strcmp(image->architecture, "x86_64") != 0) {
        return DAK_INSTALLER_INVALID_IMAGE;
    }
    if (!image->signature_verified) {
        return DAK_INSTALLER_UNTRUSTED_IMAGE;
    }
    if (!request->backup_destination_ready ||
        !has_terminated_text(request->backup_disk_id,
                             sizeof(request->backup_disk_id)) ||
        strcmp(request->backup_disk_id, disk->stable_id) == 0) {
        return DAK_INSTALLER_BACKUP_REQUIRED;
    }
    if (!request->recovery_environment_ready) {
        return DAK_INSTALLER_RECOVERY_REQUIRED;
    }
    if (!request->explicit_consent) {
        return DAK_INSTALLER_CONSENT_REQUIRED;
    }
    if (!has_terminated_text(request->confirmation_id,
                             sizeof(request->confirmation_id)) ||
        strcmp(request->confirmation_id, disk->stable_id) != 0) {
        return DAK_INSTALLER_CONFIRMATION_MISMATCH;
    }
    if (dak_installer_validate_layout(disk, layout) != DAK_INSTALLER_OK) {
        return DAK_INSTALLER_INVALID_LAYOUT;
    }

    for (i = 0u; i < layout->partition_count; ++i) {
        const dak_installer_partition *part = &layout->partitions[i];
        uint64_t capacity;
        if (!multiply_u64(part->sector_count, disk->logical_sector_bytes,
                          &capacity)) {
            return DAK_INSTALLER_INVALID_LAYOUT;
        }
        if (part->kind == DAK_INSTALLER_PARTITION_SYSTEM_A) {
            system_a_fits = image->image_bytes <= capacity;
        } else if (part->kind == DAK_INSTALLER_PARTITION_SYSTEM_B) {
            system_b_fits = image->image_bytes <= capacity;
        }
    }
    return (system_a_fits && system_b_fits)
        ? DAK_INSTALLER_OK : DAK_INSTALLER_INSUFFICIENT_CAPACITY;
}

static void report_progress(
    const dak_installer_backend *backend,
    dak_installer_phase phase,
    const char *message
) {
    if (backend->progress != NULL) {
        backend->progress(backend->context, phase, message);
    }
}

static dak_installer_result make_result(
    dak_installer_status status,
    dak_installer_phase phase,
    bool write_attempted,
    bool rollback_attempted,
    bool rollback_verified
) {
    dak_installer_result result;
    result.status = status;
    result.phase = phase;
    result.write_attempted = write_attempted;
    result.rollback_attempted = rollback_attempted;
    result.rollback_verified = rollback_verified;
    return result;
}

dak_installer_result dak_installer_execute(
    const dak_installer_request *request,
    const dak_installer_backend *backend
) {
    dak_installer_status status;
    dak_installer_status rollback_status;
    dak_installer_phase phase = DAK_INSTALLER_PHASE_PREFLIGHT;
    bool write_attempted = false;

    status = dak_installer_preflight(request);
    if (status != DAK_INSTALLER_OK) {
        return make_result(status, DAK_INSTALLER_PHASE_PREFLIGHT,
                           false, false, false);
    }

    if (backend == NULL ||
        backend->verify_source == NULL ||
        backend->create_backup == NULL ||
        backend->verify_backup == NULL ||
        backend->write_partition_table == NULL ||
        backend->format_partitions == NULL ||
        backend->copy_system_image == NULL ||
        backend->install_bootloader == NULL ||
        backend->verify_installation == NULL ||
        backend->publish_boot_entry == NULL ||
        backend->rollback == NULL ||
        backend->verify_rollback == NULL) {
        return make_result(DAK_INSTALLER_BACKEND_UNAVAILABLE,
                           DAK_INSTALLER_PHASE_PREFLIGHT,
                           false, false, false);
    }

#define DAK_RUN_STEP(callback, phase_value, message_value, ...) \
    do { \
        phase = (phase_value); \
        report_progress(backend, phase, (message_value)); \
        status = backend->callback(backend->context, __VA_ARGS__); \
        if (status != DAK_INSTALLER_OK) { \
            goto failed; \
        } \
    } while (0)

    DAK_RUN_STEP(verify_source, DAK_INSTALLER_PHASE_VERIFYING_SOURCE,
                 "Verify signed installation image", request->image);
    DAK_RUN_STEP(create_backup, DAK_INSTALLER_PHASE_BACKING_UP,
                 "Create target recovery backup", request->target,
                 request->backup_disk_id);
    DAK_RUN_STEP(verify_backup, DAK_INSTALLER_PHASE_BACKUP_VERIFICATION,
                 "Verify recovery backup", request->backup_disk_id);

    write_attempted = true;
    DAK_RUN_STEP(write_partition_table, DAK_INSTALLER_PHASE_WRITING_LAYOUT,
                 "Write GPT partition layout", request->target, request->layout);
    DAK_RUN_STEP(format_partitions, DAK_INSTALLER_PHASE_FORMATTING,
                 "Format selected system partitions", request->target, request->layout);
    DAK_RUN_STEP(copy_system_image, DAK_INSTALLER_PHASE_COPYING,
                 "Copy verified system image", request->image, request->layout);
    DAK_RUN_STEP(install_bootloader, DAK_INSTALLER_PHASE_INSTALLING_BOOT,
                 "Install firmware-specific boot files", request->target, request->layout);
    DAK_RUN_STEP(verify_installation, DAK_INSTALLER_PHASE_VERIFYING_INSTALL,
                 "Verify installed system", request->image, request->layout);
    DAK_RUN_STEP(publish_boot_entry, DAK_INSTALLER_PHASE_PUBLISHING_BOOT,
                 "Publish boot entry after verification", request->target,
                 request->layout->firmware);

#undef DAK_RUN_STEP
    phase = DAK_INSTALLER_PHASE_COMMITTED;
    report_progress(backend, phase, "Installation committed");
    return make_result(DAK_INSTALLER_OK, phase, write_attempted, false, false);

failed:
#undef DAK_RUN_STEP
    if (!write_attempted) {
        return make_result(status, phase, false, false, false);
    }

    report_progress(backend, DAK_INSTALLER_PHASE_RECOVERY_REQUIRED,
                    "Installation step failed; starting rollback");
    rollback_status = backend->rollback(backend->context, request->target);
    if (rollback_status != DAK_INSTALLER_OK) {
        return make_result(DAK_INSTALLER_RECOVERY_REQUIRED,
                           DAK_INSTALLER_PHASE_RECOVERY_REQUIRED,
                           true, true, false);
    }
    rollback_status = backend->verify_rollback(backend->context, request->target);
    if (rollback_status != DAK_INSTALLER_OK) {
        return make_result(DAK_INSTALLER_RECOVERY_REQUIRED,
                           DAK_INSTALLER_PHASE_RECOVERY_REQUIRED,
                           true, true, false);
    }

    report_progress(backend, DAK_INSTALLER_PHASE_ROLLED_BACK,
                    "Previous disk state restored and verified");
    return make_result(DAK_INSTALLER_ROLLED_BACK,
                       DAK_INSTALLER_PHASE_ROLLED_BACK,
                       true, true, true);
}

const char *dak_installer_status_name(dak_installer_status status) {
    switch (status) {
        case DAK_INSTALLER_OK: return "ok";
        case DAK_INSTALLER_ROLLED_BACK: return "rolled back";
        case DAK_INSTALLER_INVALID_ARGUMENT: return "invalid argument";
        case DAK_INSTALLER_INVALID_DISK: return "invalid disk descriptor";
        case DAK_INSTALLER_DISK_UNAVAILABLE: return "disk is unavailable";
        case DAK_INSTALLER_DUPLICATE_DISK: return "duplicate stable disk ID";
        case DAK_INSTALLER_INSUFFICIENT_CAPACITY: return "insufficient capacity";
        case DAK_INSTALLER_BUFFER_TOO_SMALL: return "partition buffer too small";
        case DAK_INSTALLER_INVALID_LAYOUT: return "invalid partition layout";
        case DAK_INSTALLER_INVALID_IMAGE: return "invalid installation image";
        case DAK_INSTALLER_UNTRUSTED_IMAGE: return "image signature is not verified";
        case DAK_INSTALLER_BACKUP_REQUIRED: return "verified backup destination required";
        case DAK_INSTALLER_RECOVERY_REQUIRED: return "recovery environment required";
        case DAK_INSTALLER_CONSENT_REQUIRED: return "explicit consent required";
        case DAK_INSTALLER_CONFIRMATION_MISMATCH: return "disk confirmation does not match";
        case DAK_INSTALLER_BACKEND_UNAVAILABLE: return "privileged storage backend unavailable";
        case DAK_INSTALLER_BACKEND_FAILED: return "installation backend failed";
        case DAK_INSTALLER_CANCELLED: return "cancelled";
        default: return "unknown installer status";
    }
}

const char *dak_installer_phase_name(dak_installer_phase phase) {
    switch (phase) {
        case DAK_INSTALLER_PHASE_IDLE: return "idle";
        case DAK_INSTALLER_PHASE_PREFLIGHT: return "preflight";
        case DAK_INSTALLER_PHASE_VERIFYING_SOURCE: return "verifying source";
        case DAK_INSTALLER_PHASE_BACKING_UP: return "backing up";
        case DAK_INSTALLER_PHASE_BACKUP_VERIFICATION: return "verifying backup";
        case DAK_INSTALLER_PHASE_WRITING_LAYOUT: return "writing layout";
        case DAK_INSTALLER_PHASE_FORMATTING: return "formatting";
        case DAK_INSTALLER_PHASE_COPYING: return "copying";
        case DAK_INSTALLER_PHASE_INSTALLING_BOOT: return "installing boot files";
        case DAK_INSTALLER_PHASE_VERIFYING_INSTALL: return "verifying installation";
        case DAK_INSTALLER_PHASE_PUBLISHING_BOOT: return "publishing boot entry";
        case DAK_INSTALLER_PHASE_COMMITTED: return "committed";
        case DAK_INSTALLER_PHASE_ROLLED_BACK: return "rolled back";
        case DAK_INSTALLER_PHASE_RECOVERY_REQUIRED: return "recovery required";
        default: return "unknown phase";
    }
}
