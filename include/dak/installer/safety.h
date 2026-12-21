#ifndef DAK_INSTALLER_SAFETY_H
#define DAK_INSTALLER_SAFETY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_INSTALLER_DEVICE_ID_MAX 128U
#define DAK_INSTALLER_CONFIRMATION_MAX 160U
#define DAK_INSTALLER_MAX_PARTITIONS 4096U
#define DAK_INSTALLER_ALIGNMENT_BYTES UINT64_C(1048576)

typedef enum DakInstallerStatus {
    DAK_INSTALLER_OK = 0,
    DAK_INSTALLER_INVALID_ARGUMENT,
    DAK_INSTALLER_UNSAFE_TARGET,
    DAK_INSTALLER_IDENTITY_CHANGED,
    DAK_INSTALLER_CONFIRMATION_MISMATCH,
    DAK_INSTALLER_INVALID_LAYOUT,
    DAK_INSTALLER_SOURCE_UNVERIFIED,
    DAK_INSTALLER_LICENSE_NOT_ACCEPTED,
    DAK_INSTALLER_DATA_SAFETY_UNCONFIRMED,
    DAK_INSTALLER_LAYOUT_NOT_REVIEWED,
    DAK_INSTALLER_BACKEND_NOT_READY
} DakInstallerStatus;

typedef enum DakInstallerFirmware {
    DAK_INSTALLER_FIRMWARE_BIOS = 1,
    DAK_INSTALLER_FIRMWARE_UEFI = 2
} DakInstallerFirmware;

typedef enum DakInstallerPartitionKind {
    DAK_INSTALLER_PARTITION_EFI = 1,
    DAK_INSTALLER_PARTITION_BIOS_BOOT = 2,
    DAK_INSTALLER_PARTITION_SYSTEM_A = 3,
    DAK_INSTALLER_PARTITION_SYSTEM_B = 4,
    DAK_INSTALLER_PARTITION_RECOVERY = 5,
    DAK_INSTALLER_PARTITION_USER_DATA = 6,
    DAK_INSTALLER_PARTITION_DATA = 7
} DakInstallerPartitionKind;

/*
 * A read-only inventory snapshot. stable_id and controller_id are opaque,
 * OS-provided identifiers; callers must not substitute enumeration indexes
 * or expose raw hardware serial numbers as display labels.
 */
typedef struct DakInstallerDevice {
    const char *stable_id;
    const char *controller_id;
    uint64_t capacity_bytes;
    uint32_t logical_sector_bytes;
    uint32_t physical_sector_bytes;
    bool removable;
    bool installer_source;
    bool boot_device;
    bool writable;
} DakInstallerDevice;

typedef struct DakInstallerPartition {
    uint64_t start_lba;
    uint64_t sector_count;
    DakInstallerPartitionKind kind;
} DakInstallerPartition;

typedef struct DakInstallerEvidence {
    bool source_digest_verified;
    bool source_signature_verified;
    bool license_accepted;
    bool target_contains_data;
    bool backup_verified;
    bool empty_target_verified;
    bool layout_reviewed;
    bool controller_driver_qualified;
    bool block_writer_ready;
    bool filesystem_writer_ready;
    bool recovery_journal_ready;
    bool boot_entry_writer_ready;
} DakInstallerEvidence;

typedef enum DakInstallerPhase {
    DAK_INSTALLER_PHASE_DISCOVERED = 0,
    DAK_INSTALLER_PHASE_SOURCE_VERIFIED,
    DAK_INSTALLER_PHASE_LICENSE_ACCEPTED,
    DAK_INSTALLER_PHASE_TARGET_SELECTED,
    DAK_INSTALLER_PHASE_DATA_SAFETY_CONFIRMED,
    DAK_INSTALLER_PHASE_LAYOUT_REVIEWED,
    DAK_INSTALLER_PHASE_READY_TO_STAGE,
    DAK_INSTALLER_PHASE_STAGING,
    DAK_INSTALLER_PHASE_BOOT_ENTRY_STAGED,
    DAK_INSTALLER_PHASE_FIRST_BOOT_PENDING,
    DAK_INSTALLER_PHASE_FIRST_BOOT_VERIFIED,
    DAK_INSTALLER_PHASE_COMPLETE,
    DAK_INSTALLER_PHASE_ROLLING_BACK,
    DAK_INSTALLER_PHASE_ROLLED_BACK,
    DAK_INSTALLER_PHASE_FAILED,
    DAK_INSTALLER_PHASE_ABORTED,
    DAK_INSTALLER_PHASE_COUNT
} DakInstallerPhase;

DakInstallerStatus dak_installer_validate_target(
    const DakInstallerDevice *target,
    const char *installer_source_id,
    bool allow_removable_target
);

bool dak_installer_device_snapshot_matches(
    const DakInstallerDevice *selected,
    const DakInstallerDevice *current
);

bool dak_installer_typed_confirmation_matches(
    const DakInstallerDevice *target,
    const char *typed_confirmation
);

DakInstallerStatus dak_installer_validate_layout(
    const DakInstallerDevice *target,
    const DakInstallerPartition *partitions,
    size_t partition_count,
    DakInstallerFirmware firmware
);

/*
 * Admission only. DAK currently has no qualified physical-disk installer
 * backend; this function never opens a device, formats a filesystem or writes
 * sectors. A successful result means every supplied readiness gate passed.
 */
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
);

bool dak_installer_transition_valid(
    DakInstallerPhase current,
    DakInstallerPhase next
);

#ifdef __cplusplus
}
#endif

#endif
