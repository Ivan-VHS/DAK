#include "dak/installer/safety.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GIB (UINT64_C(1024) * UINT64_C(1024) * UINT64_C(1024))

static DakInstallerDevice make_target(void) {
    DakInstallerDevice target = {
        "/dev/disk/by-id/nvme-target-01",
        "pci:0000:03:00.0/nvme",
        UINT64_C(64) * GIB,
        512U,
        4096U,
        false,
        false,
        false,
        true
    };
    return target;
}

static void make_uefi_layout(DakInstallerPartition *parts) {
    parts[0] = (DakInstallerPartition){
        UINT64_C(2048), UINT64_C(524288), DAK_INSTALLER_PARTITION_EFI
    };
    parts[1] = (DakInstallerPartition){
        UINT64_C(526336), UINT64_C(16777216), DAK_INSTALLER_PARTITION_SYSTEM_A
    };
    parts[2] = (DakInstallerPartition){
        UINT64_C(17303552), UINT64_C(16777216), DAK_INSTALLER_PARTITION_SYSTEM_B
    };
    parts[3] = (DakInstallerPartition){
        UINT64_C(34080768), UINT64_C(8388608), DAK_INSTALLER_PARTITION_RECOVERY
    };
    parts[4] = (DakInstallerPartition){
        UINT64_C(42469376), UINT64_C(91748352), DAK_INSTALLER_PARTITION_USER_DATA
    };
}

static void make_bios_layout(DakInstallerPartition *parts) {
    parts[0] = (DakInstallerPartition){
        UINT64_C(2048), UINT64_C(2048), DAK_INSTALLER_PARTITION_BIOS_BOOT
    };
    parts[1] = (DakInstallerPartition){
        UINT64_C(4096), UINT64_C(16777216), DAK_INSTALLER_PARTITION_SYSTEM_A
    };
    parts[2] = (DakInstallerPartition){
        UINT64_C(16781312), UINT64_C(16777216), DAK_INSTALLER_PARTITION_SYSTEM_B
    };
    parts[3] = (DakInstallerPartition){
        UINT64_C(33558528), UINT64_C(8388608), DAK_INSTALLER_PARTITION_RECOVERY
    };
    parts[4] = (DakInstallerPartition){
        UINT64_C(41947136), UINT64_C(91748352), DAK_INSTALLER_PARTITION_USER_DATA
    };
}

static DakInstallerEvidence make_ready_evidence(void) {
    DakInstallerEvidence evidence = {
        true, true, true, true, true, false, true,
        true, true, true, true, true
    };
    return evidence;
}

static void test_target_admission_and_confirmation(void) {
    DakInstallerDevice target = make_target();

    assert(dak_installer_validate_target(
        &target, "/dev/disk/by-id/usb-installer", false
    ) == DAK_INSTALLER_OK);
    assert(dak_installer_typed_confirmation_matches(
        &target, "ERASE /dev/disk/by-id/nvme-target-01"
    ));
    assert(!dak_installer_typed_confirmation_matches(
        &target, "ERASE disk0"
    ));

    target.removable = true;
    assert(dak_installer_validate_target(
        &target, "/dev/disk/by-id/usb-installer", false
    ) == DAK_INSTALLER_UNSAFE_TARGET);
    assert(dak_installer_validate_target(
        &target, "/dev/disk/by-id/usb-installer", true
    ) == DAK_INSTALLER_OK);

    target.removable = false;
    target.boot_device = true;
    assert(dak_installer_validate_target(
        &target, "/dev/disk/by-id/usb-installer", true
    ) == DAK_INSTALLER_UNSAFE_TARGET);
    target.boot_device = false;

    target.installer_source = true;
    assert(dak_installer_validate_target(
        &target, "/dev/disk/by-id/usb-installer", true
    ) == DAK_INSTALLER_UNSAFE_TARGET);
    target.installer_source = false;

    target.writable = false;
    assert(dak_installer_validate_target(
        &target, "/dev/disk/by-id/usb-installer", true
    ) == DAK_INSTALLER_UNSAFE_TARGET);
    target.writable = true;

    assert(dak_installer_validate_target(
        &target, target.stable_id, true
    ) == DAK_INSTALLER_UNSAFE_TARGET);
}

static void test_snapshot_revalidation(void) {
    DakInstallerDevice selected = make_target();
    DakInstallerDevice current = make_target();

    assert(dak_installer_device_snapshot_matches(&selected, &current));
    current.capacity_bytes -= UINT64_C(512);
    assert(!dak_installer_device_snapshot_matches(&selected, &current));
    current = make_target();
    current.controller_id = "pci:0000:04:00.0/nvme";
    assert(!dak_installer_device_snapshot_matches(&selected, &current));
}

static void test_layout_validation(void) {
    DakInstallerDevice target = make_target();
    DakInstallerPartition parts[5];
    make_uefi_layout(parts);

    assert(dak_installer_validate_layout(
        &target, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI
    ) == DAK_INSTALLER_OK);
    assert(dak_installer_validate_layout(
        &target, parts, 5U, DAK_INSTALLER_FIRMWARE_BIOS
    ) == DAK_INSTALLER_INVALID_LAYOUT);

    make_bios_layout(parts);
    assert(dak_installer_validate_layout(
        &target, parts, 5U, DAK_INSTALLER_FIRMWARE_BIOS
    ) == DAK_INSTALLER_OK);

    make_uefi_layout(parts);
    parts[2].start_lba = parts[1].start_lba;
    assert(dak_installer_validate_layout(
        &target, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI
    ) == DAK_INSTALLER_INVALID_LAYOUT);

    make_uefi_layout(parts);
    parts[4].start_lba = UINT64_MAX - UINT64_C(3);
    parts[4].sector_count = UINT64_C(32);
    assert(dak_installer_validate_layout(
        &target, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI
    ) == DAK_INSTALLER_INVALID_LAYOUT);

    make_uefi_layout(parts);
    parts[0].start_lba += UINT64_C(1);
    assert(dak_installer_validate_layout(
        &target, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI
    ) == DAK_INSTALLER_INVALID_LAYOUT);

    {
        DakInstallerPartition too_many[DAK_INSTALLER_MAX_PARTITIONS + 1U];
        memset(too_many, 0, sizeof(too_many));
        assert(dak_installer_validate_layout(
            &target, too_many, DAK_INSTALLER_MAX_PARTITIONS + 1U,
            DAK_INSTALLER_FIRMWARE_UEFI
        ) == DAK_INSTALLER_INVALID_ARGUMENT);
    }
}

static void test_commit_admission_fails_closed(void) {
    DakInstallerDevice selected = make_target();
    DakInstallerDevice current = make_target();
    DakInstallerPartition parts[5];
    DakInstallerEvidence evidence = make_ready_evidence();
    const char *confirmation = "ERASE /dev/disk/by-id/nvme-target-01";

    make_uefi_layout(parts);

    evidence.target_contains_data = true;
    evidence.backup_verified = false;
    assert(dak_installer_commit_admission(
        &selected, &current, "/dev/disk/by-id/usb-installer", false,
        confirmation, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI, &evidence
    ) == DAK_INSTALLER_DATA_SAFETY_UNCONFIRMED);

    evidence = make_ready_evidence();
    evidence.block_writer_ready = false;
    assert(dak_installer_commit_admission(
        &selected, &current, "/dev/disk/by-id/usb-installer", false,
        confirmation, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI, &evidence
    ) == DAK_INSTALLER_BACKEND_NOT_READY);

    evidence = make_ready_evidence();
    current.capacity_bytes -= UINT64_C(512);
    assert(dak_installer_commit_admission(
        &selected, &current, "/dev/disk/by-id/usb-installer", false,
        confirmation, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI, &evidence
    ) == DAK_INSTALLER_IDENTITY_CHANGED);

    current = make_target();
    evidence = make_ready_evidence();
    assert(dak_installer_commit_admission(
        &selected, &current, "/dev/disk/by-id/usb-installer", false,
        confirmation, parts, 5U, DAK_INSTALLER_FIRMWARE_UEFI, &evidence
    ) == DAK_INSTALLER_OK);
}

static void test_install_phase_graph(void) {
    assert(dak_installer_transition_valid(
        DAK_INSTALLER_PHASE_DISCOVERED, DAK_INSTALLER_PHASE_SOURCE_VERIFIED
    ));
    assert(dak_installer_transition_valid(
        DAK_INSTALLER_PHASE_LAYOUT_REVIEWED, DAK_INSTALLER_PHASE_READY_TO_STAGE
    ));
    assert(!dak_installer_transition_valid(
        DAK_INSTALLER_PHASE_DISCOVERED, DAK_INSTALLER_PHASE_STAGING
    ));
    assert(dak_installer_transition_valid(
        DAK_INSTALLER_PHASE_STAGING, DAK_INSTALLER_PHASE_ROLLING_BACK
    ));
    assert(dak_installer_transition_valid(
        DAK_INSTALLER_PHASE_ROLLING_BACK, DAK_INSTALLER_PHASE_ROLLED_BACK
    ));
    assert(!dak_installer_transition_valid(
        DAK_INSTALLER_PHASE_COMPLETE, DAK_INSTALLER_PHASE_ABORTED
    ));
}

int main(void) {
    test_target_admission_and_confirmation();
    test_snapshot_revalidation();
    test_layout_validation();
    test_commit_admission_fails_closed();
    test_install_phase_graph();
    puts("DAK installer safety tests passed");
    return 0;
}
