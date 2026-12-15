#include "dak/installer/safety.h"

#include <stdio.h>
#include <string.h>

static bool text_valid(const char *text, size_t maximum_length) {
    size_t index;

    if (text == NULL || maximum_length == 0U) {
        return false;
    }

    for (index = 0U; index < maximum_length; ++index) {
        if (text[index] == '\0') {
            return index != 0U;
        }
    }
    return false;
}

static bool sector_size_valid(uint32_t bytes) {
    return bytes == 512U || bytes == 4096U;
}

static bool device_descriptor_valid(const DakInstallerDevice *device) {
    if (device == NULL ||
        !text_valid(device->stable_id, DAK_INSTALLER_DEVICE_ID_MAX) ||
        !text_valid(device->controller_id, DAK_INSTALLER_DEVICE_ID_MAX)) {
        return false;
    }

    if (device->capacity_bytes <= DAK_INSTALLER_ALIGNMENT_BYTES ||
        !sector_size_valid(device->logical_sector_bytes) ||
        !sector_size_valid(device->physical_sector_bytes) ||
        device->physical_sector_bytes < device->logical_sector_bytes ||
        device->physical_sector_bytes % device->logical_sector_bytes != 0U ||
        device->capacity_bytes % device->logical_sector_bytes != 0U) {
        return false;
    }

    return true;
}

DakInstallerStatus dak_installer_validate_target(
    const DakInstallerDevice *target,
    const char *installer_source_id,
    bool allow_removable_target
) {
    if (!device_descriptor_valid(target) ||
        !text_valid(installer_source_id, DAK_INSTALLER_DEVICE_ID_MAX)) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }

    if (strcmp(target->stable_id, installer_source_id) == 0 ||
        target->installer_source ||
        target->boot_device ||
        !target->writable ||
        (target->removable && !allow_removable_target)) {
        return DAK_INSTALLER_UNSAFE_TARGET;
    }

    return DAK_INSTALLER_OK;
}

bool dak_installer_device_snapshot_matches(
    const DakInstallerDevice *selected,
    const DakInstallerDevice *current
) {
    if (!device_descriptor_valid(selected) ||
        !device_descriptor_valid(current)) {
        return false;
    }

    return strcmp(selected->stable_id, current->stable_id) == 0 &&
           strcmp(selected->controller_id, current->controller_id) == 0 &&
           selected->capacity_bytes == current->capacity_bytes &&
           selected->logical_sector_bytes == current->logical_sector_bytes &&
           selected->physical_sector_bytes == current->physical_sector_bytes &&
           selected->removable == current->removable &&
           selected->installer_source == current->installer_source &&
           selected->boot_device == current->boot_device &&
           selected->writable == current->writable;
}

bool dak_installer_typed_confirmation_matches(
    const DakInstallerDevice *target,
    const char *typed_confirmation
) {
    char expected[DAK_INSTALLER_CONFIRMATION_MAX];
    int written;

    if (!device_descriptor_valid(target) ||
        !text_valid(typed_confirmation, DAK_INSTALLER_CONFIRMATION_MAX)) {
        return false;
    }

    written = snprintf(expected, sizeof(expected), "ERASE %s", target->stable_id);
    if (written < 0 || (size_t)written >= sizeof(expected)) {
        return false;
    }

    return strcmp(expected, typed_confirmation) == 0;
}

DakInstallerStatus dak_installer_validate_layout(
    const DakInstallerDevice *target,
    const DakInstallerPartition *partitions,
    size_t partition_count,
    DakInstallerFirmware firmware
) {
    uint64_t total_lbas;
    uint64_t alignment_lbas;
    size_t index;
    size_t other_index;
    size_t efi_count = 0U;
    size_t bios_boot_count = 0U;
    size_t system_a_count = 0U;
    size_t system_b_count = 0U;
    size_t recovery_count = 0U;
    size_t user_data_count = 0U;

    if (!device_descriptor_valid(target) || partitions == NULL ||
        partition_count < 4U ||
        partition_count > (size_t)DAK_INSTALLER_MAX_PARTITIONS ||
        (firmware != DAK_INSTALLER_FIRMWARE_BIOS &&
         firmware != DAK_INSTALLER_FIRMWARE_UEFI)) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }

    total_lbas = target->capacity_bytes / target->logical_sector_bytes;
    alignment_lbas = DAK_INSTALLER_ALIGNMENT_BYTES / target->logical_sector_bytes;

    for (index = 0U; index < partition_count; ++index) {
        const DakInstallerPartition *partition = &partitions[index];
        uint64_t end_lba;

        if (partition->sector_count == 0U ||
            partition->start_lba < alignment_lbas ||
            partition->start_lba % alignment_lbas != 0U ||
            partition->start_lba >= total_lbas ||
            partition->sector_count > total_lbas - partition->start_lba) {
            return DAK_INSTALLER_INVALID_LAYOUT;
        }

        /* The subtraction check above makes this addition non-overflowing. */
        end_lba = partition->start_lba + partition->sector_count;

        switch (partition->kind) {
            case DAK_INSTALLER_PARTITION_EFI:
                ++efi_count;
                break;
            case DAK_INSTALLER_PARTITION_BIOS_BOOT:
                ++bios_boot_count;
                break;
            case DAK_INSTALLER_PARTITION_SYSTEM_A:
                ++system_a_count;
                break;
            case DAK_INSTALLER_PARTITION_SYSTEM_B:
                ++system_b_count;
                break;
            case DAK_INSTALLER_PARTITION_RECOVERY:
                ++recovery_count;
                break;
            case DAK_INSTALLER_PARTITION_USER_DATA:
                ++user_data_count;
                break;
            case DAK_INSTALLER_PARTITION_DATA:
                /* Additional data partitions are supported within the bound. */
                break;
            default:
                return DAK_INSTALLER_INVALID_LAYOUT;
        }

        for (other_index = 0U; other_index < index; ++other_index) {
            const DakInstallerPartition *other = &partitions[other_index];
            const uint64_t other_end = other->start_lba + other->sector_count;

            if (partition->start_lba < other_end &&
                other->start_lba < end_lba) {
                return DAK_INSTALLER_INVALID_LAYOUT;
            }
        }
    }

    if (system_a_count != 1U || system_b_count != 1U ||
        recovery_count != 1U || user_data_count > 1U ||
        efi_count > 1U || bios_boot_count > 1U) {
        return DAK_INSTALLER_INVALID_LAYOUT;
    }

    if (firmware == DAK_INSTALLER_FIRMWARE_UEFI) {
        if (efi_count != 1U || bios_boot_count != 0U) {
            return DAK_INSTALLER_INVALID_LAYOUT;
        }
    } else if (efi_count != 0U || bios_boot_count != 1U) {
        return DAK_INSTALLER_INVALID_LAYOUT;
    }

    return DAK_INSTALLER_OK;
}

DakInstallerStatus dak_installer_commit_admission(
    const DakInstallerDevice *selected_snapshot,
    const DakInstallerDevice *current_target,
    const char *installer_source_id,
    bool allow_removable_target,
    const char *typed_confirmation,
    const DakInstallerPartition *partitions,
    size_t partition_count,
    DakInstallerFirmware firmware,
    const DakInstallerEvidence *evidence
) {
    DakInstallerStatus status;

    if (evidence == NULL) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }

    if (!dak_installer_device_snapshot_matches(selected_snapshot, current_target)) {
        return DAK_INSTALLER_IDENTITY_CHANGED;
    }

    status = dak_installer_validate_target(
        current_target, installer_source_id, allow_removable_target
    );
    if (status != DAK_INSTALLER_OK) {
        return status;
    }

    if (!dak_installer_typed_confirmation_matches(
            current_target, typed_confirmation)) {
        return DAK_INSTALLER_CONFIRMATION_MISMATCH;
    }

    status = dak_installer_validate_layout(
        current_target, partitions, partition_count, firmware
    );
    if (status != DAK_INSTALLER_OK) {
        return status;
    }

    if (!evidence->source_digest_verified ||
        !evidence->source_signature_verified) {
        return DAK_INSTALLER_SOURCE_UNVERIFIED;
    }
    if (!evidence->license_accepted) {
        return DAK_INSTALLER_LICENSE_NOT_ACCEPTED;
    }
    if (evidence->target_contains_data) {
        if (!evidence->backup_verified) {
            return DAK_INSTALLER_DATA_SAFETY_UNCONFIRMED;
        }
    } else if (!evidence->empty_target_verified) {
        return DAK_INSTALLER_DATA_SAFETY_UNCONFIRMED;
    }
    if (!evidence->layout_reviewed) {
        return DAK_INSTALLER_LAYOUT_NOT_REVIEWED;
    }

    if (!evidence->controller_driver_qualified ||
        !evidence->block_writer_ready ||
        !evidence->filesystem_writer_ready ||
        !evidence->recovery_journal_ready ||
        !evidence->boot_entry_writer_ready) {
        return DAK_INSTALLER_BACKEND_NOT_READY;
    }

    return DAK_INSTALLER_OK;
}

bool dak_installer_transition_valid(
    DakInstallerPhase current,
    DakInstallerPhase next
) {
    if (current < DAK_INSTALLER_PHASE_DISCOVERED ||
        current >= DAK_INSTALLER_PHASE_COUNT ||
        next < DAK_INSTALLER_PHASE_DISCOVERED ||
        next >= DAK_INSTALLER_PHASE_COUNT) {
        return false;
    }

    if (next == DAK_INSTALLER_PHASE_FAILED) {
        return current != DAK_INSTALLER_PHASE_COMPLETE &&
               current != DAK_INSTALLER_PHASE_ROLLED_BACK &&
               current != DAK_INSTALLER_PHASE_ABORTED &&
               current != DAK_INSTALLER_PHASE_FAILED;
    }

    if (next == DAK_INSTALLER_PHASE_ABORTED) {
        return current <= DAK_INSTALLER_PHASE_READY_TO_STAGE;
    }

    if (next == DAK_INSTALLER_PHASE_ROLLING_BACK) {
        return current == DAK_INSTALLER_PHASE_STAGING ||
               current == DAK_INSTALLER_PHASE_BOOT_ENTRY_STAGED ||
               current == DAK_INSTALLER_PHASE_FIRST_BOOT_PENDING;
    }

    if (current == DAK_INSTALLER_PHASE_ROLLING_BACK &&
        next == DAK_INSTALLER_PHASE_ROLLED_BACK) {
        return true;
    }

    switch (current) {
        case DAK_INSTALLER_PHASE_DISCOVERED:
            return next == DAK_INSTALLER_PHASE_SOURCE_VERIFIED;
        case DAK_INSTALLER_PHASE_SOURCE_VERIFIED:
            return next == DAK_INSTALLER_PHASE_LICENSE_ACCEPTED;
        case DAK_INSTALLER_PHASE_LICENSE_ACCEPTED:
            return next == DAK_INSTALLER_PHASE_TARGET_SELECTED;
        case DAK_INSTALLER_PHASE_TARGET_SELECTED:
            return next == DAK_INSTALLER_PHASE_DATA_SAFETY_CONFIRMED;
        case DAK_INSTALLER_PHASE_DATA_SAFETY_CONFIRMED:
            return next == DAK_INSTALLER_PHASE_LAYOUT_REVIEWED;
        case DAK_INSTALLER_PHASE_LAYOUT_REVIEWED:
            return next == DAK_INSTALLER_PHASE_READY_TO_STAGE;
        case DAK_INSTALLER_PHASE_READY_TO_STAGE:
            return next == DAK_INSTALLER_PHASE_STAGING;
        case DAK_INSTALLER_PHASE_STAGING:
            return next == DAK_INSTALLER_PHASE_BOOT_ENTRY_STAGED;
        case DAK_INSTALLER_PHASE_BOOT_ENTRY_STAGED:
            return next == DAK_INSTALLER_PHASE_FIRST_BOOT_PENDING;
        case DAK_INSTALLER_PHASE_FIRST_BOOT_PENDING:
            return next == DAK_INSTALLER_PHASE_FIRST_BOOT_VERIFIED;
        case DAK_INSTALLER_PHASE_FIRST_BOOT_VERIFIED:
            return next == DAK_INSTALLER_PHASE_COMPLETE;
        default:
            return false;
    }
}
