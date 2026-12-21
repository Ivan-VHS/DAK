#include "dak/virtualization/vm_manager.h"

#include <stdio.h>
#include <string.h>

static int contains(const dak_vm_command *command, const char *expected)
{
    size_t index;
    for (index = 0U; index < command->argc; ++index) {
        if (strcmp(command->argv[index], expected) == 0) return 1;
    }
    return 0;
}

int main(void)
{
    dak_vm_config config;
    dak_vm_command command;
    char error[DAK_VM_ERROR_CAP] = {0};

    memset(&config, 0, sizeof(config));
    config.guest = DAK_VM_GUEST_X86_64;
    config.acceleration = DAK_VM_ACCEL_SOFTWARE;
    config.iso_path = "dak-test.iso";
    config.disk_path = "guest.qcow2";
    config.memory_mib = 4096U;
    config.vcpus = 4U;
    config.test_mode = 1;

    if (!dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))) {
        (void)fprintf(stderr, "x86_64 profile rejected: %s\n", error);
        return 1;
    }
    if (!contains(&command, "qemu-system-x86_64")
        || !contains(&command, "q35,accel=tcg")
        || !contains(&command, "4096")
        || !contains(&command, "4")
        || !contains(&command, "virtio-blk-pci,drive=vdisk")
        || !contains(&command, "virtio-vga")
        || !contains(&command, "virtio-keyboard-pci")
        || !contains(&command, "virtio-tablet-pci")
        || !contains(&command, "none")
        || !contains(&command, "-snapshot")) {
        (void)fprintf(stderr, "x86_64 command is missing a required isolated test-mode argument\n");
        return 2;
    }

    config.guest = DAK_VM_GUEST_AARCH64;
    config.iso_path = "arm64-test.iso";
    config.firmware_path = "AAVMF_CODE.fd";
    config.disk_path = NULL;
    config.network_enabled = 1;
    config.acceleration = DAK_VM_ACCEL_AUTO;
#if (defined(_WIN32) && (defined(_M_X64) || defined(__x86_64__))) \
    || ((defined(__linux__) || defined(__APPLE__)) && defined(__x86_64__))
    if (!dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))
        || !contains(&command, "virt,accel=tcg")) {
        (void)fprintf(stderr, "cross-architecture AUTO mode must fall back to TCG\n");
        return 8;
    }
#endif
    config.acceleration = DAK_VM_ACCEL_SOFTWARE;
    if (!dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))) {
        (void)fprintf(stderr, "ARM64 profile rejected: %s\n", error);
        return 3;
    }
    if (!contains(&command, "qemu-system-aarch64")
        || !contains(&command, "virt,accel=tcg")
        || !contains(&command, "AAVMF_CODE.fd")
        || !contains(&command, "file=arm64-test.iso,format=raw,if=none,id=bootiso,media=cdrom,readonly=on")
        || !contains(&command, "virtio-scsi-pci,id=scsi0")
        || !contains(&command, "scsi-cd,drive=bootiso,bus=scsi0.0,bootindex=1")
        || !contains(&command, "user,model=virtio-net-device")
        || !contains(&command, "virtio-rng-device")
        || !contains(&command, "virtio-gpu-pci")
        || !contains(&command, "virtio-keyboard-device")
        || !contains(&command, "virtio-tablet-device")) {
        (void)fprintf(stderr, "ARM64 command is missing a required platform device\n");
        return 4;
    }

    config.vcpus = 0U;
    if (dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))
        || strstr(error, "CPU count") == NULL) {
        (void)fprintf(stderr, "invalid vCPU count was not rejected\n");
        return 9;
    }
    config.vcpus = 4U;

    config.memory_mib = 256U;
    if (dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))
        || strstr(error, "memory") == NULL) {
        (void)fprintf(stderr, "invalid memory size was not rejected\n");
        return 5;
    }

    config.memory_mib = 2048U;
    config.disk_path = "bad,disk.qcow2";
    if (dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))
        || strstr(error, "disk path") == NULL) {
        (void)fprintf(stderr, "ambiguous QEMU drive path was not rejected\n");
        return 6;
    }

    config.disk_path = NULL;
    config.firmware_path = NULL;
    if (dak_vm_build_qemu_argv(&config, &command, error, sizeof(error))
        || strstr(error, "firmware") == NULL) {
        (void)fprintf(stderr, "ARM64 ISO launch without UEFI firmware was not rejected\n");
        return 7;
    }

    (void)puts("DAK virtualization manager tests passed.");
    return 0;
}
