#include "dak/virtualization/vm_manager.h"

#include <stdio.h>
#include <string.h>

static int fail(char *error, size_t capacity, const char *message)
{
    if (error != NULL && capacity > 0U) {
        (void)snprintf(error, capacity, "%s", message);
    }
    return 0;
}

static int add_arg(dak_vm_command *command, char *value, char *error, size_t capacity)
{
    if (command->argc + 1U >= DAK_VM_MAX_ARGS) {
        return fail(error, capacity, "internal QEMU argument limit exceeded");
    }
    command->argv[command->argc++] = value;
    command->argv[command->argc] = NULL;
    return 1;
}

static int path_is_qemu_safe(const char *path)
{
    /* QEMU's -drive option is comma-delimited; reject ambiguous path syntax. */
    return path != NULL && path[0] != '\0'
        && strchr(path, ',') == NULL
        && strchr(path, '\n') == NULL
        && strchr(path, '\r') == NULL;
}

static int guest_matches_host(dak_vm_guest guest)
{
#if defined(_WIN32)
#if defined(_M_ARM64) || defined(__aarch64__)
    return guest == DAK_VM_GUEST_AARCH64;
#elif defined(_M_X64) || defined(__x86_64__)
    return guest == DAK_VM_GUEST_X86_64;
#else
    (void)guest;
    return 0;
#endif
#elif defined(__APPLE__)
#if defined(__aarch64__) || defined(__arm64__)
    return guest == DAK_VM_GUEST_AARCH64;
#elif defined(__x86_64__)
    return guest == DAK_VM_GUEST_X86_64;
#else
    return 0;
#endif
#elif defined(__linux__)
#if defined(__aarch64__)
    return guest == DAK_VM_GUEST_AARCH64;
#elif defined(__x86_64__)
    return guest == DAK_VM_GUEST_X86_64;
#else
    return 0;
#endif
#else
    (void)guest;
    return 0;
#endif
}

static int select_acceleration(
    dak_vm_guest guest,
    dak_vm_acceleration requested,
    char *output,
    size_t output_capacity,
    char *error,
    size_t error_capacity
)
{
    if (requested != DAK_VM_ACCEL_AUTO
        && requested != DAK_VM_ACCEL_SOFTWARE
        && requested != DAK_VM_ACCEL_HARDWARE) {
        return fail(error, error_capacity, "unknown acceleration mode");
    }

    if (requested == DAK_VM_ACCEL_SOFTWARE
        || (requested == DAK_VM_ACCEL_AUTO && !guest_matches_host(guest))) {
        (void)snprintf(output, output_capacity, "%s", "tcg");
        return 1;
    }

#if defined(_WIN32)
    if (guest_matches_host(guest)) {
        (void)snprintf(output, output_capacity, "%s", requested == DAK_VM_ACCEL_AUTO ? "whpx:tcg" : "whpx");
        return 1;
    }
#elif defined(__APPLE__)
    if (guest_matches_host(guest)) {
        (void)snprintf(output, output_capacity, "%s", requested == DAK_VM_ACCEL_AUTO ? "hvf:tcg" : "hvf");
        return 1;
    }
#elif defined(__linux__)
    if (guest_matches_host(guest)) {
        (void)snprintf(output, output_capacity, "%s", requested == DAK_VM_ACCEL_AUTO ? "kvm:tcg" : "kvm");
        return 1;
    }
#endif

    if (requested == DAK_VM_ACCEL_HARDWARE) {
        return fail(error, error_capacity,
            "hardware acceleration is not available for this host/guest architecture pair; use --accel tcg");
    }

    (void)snprintf(output, output_capacity, "%s", "tcg");
    return 1;
}

int dak_vm_build_qemu_argv(
    const dak_vm_config *config,
    dak_vm_command *command,
    char *error,
    size_t error_capacity
)
{
    const char *binary;
    const char *machine;
    const char *video_device;
    const char *keyboard_device;
    const char *tablet_device;
    const char *rng_device;
    const char *network_device;
    const char *disk_device;

    if (config == NULL || command == NULL) {
        return fail(error, error_capacity, "configuration and command output are required");
    }
    memset(command, 0, sizeof(*command));

    if (config->guest != DAK_VM_GUEST_X86_64 && config->guest != DAK_VM_GUEST_AARCH64) {
        return fail(error, error_capacity, "unsupported guest architecture");
    }
    if (config->iso_path == NULL || config->iso_path[0] == '\0') {
        return fail(error, error_capacity, "a bootable ISO path is required");
    }
    if (config->guest == DAK_VM_GUEST_AARCH64 && !path_is_qemu_safe(config->iso_path)) {
        return fail(error, error_capacity, "ARM64 ISO path cannot contain commas or line breaks");
    }
    if (config->memory_mib < 512U || config->memory_mib > 131072U) {
        return fail(error, error_capacity, "guest memory must be between 512 and 131072 MiB");
    }
    if (config->vcpus == 0U || config->vcpus > 64U) {
        return fail(error, error_capacity, "guest CPU count must be between 1 and 64");
    }
    if (config->guest == DAK_VM_GUEST_AARCH64
        && (config->firmware_path == NULL || config->firmware_path[0] == '\0')) {
        return fail(error, error_capacity, "ARM64 ISO boot requires an AArch64 UEFI firmware image via --firmware");
    }
    if (config->disk_path != NULL && config->disk_path[0] != '\0'
        && !path_is_qemu_safe(config->disk_path)) {
        return fail(error, error_capacity, "disk path must be non-empty and cannot contain commas or line breaks");
    }

    binary = config->qemu_binary;
    if (binary == NULL || binary[0] == '\0') {
        binary = config->guest == DAK_VM_GUEST_X86_64
            ? "qemu-system-x86_64" : "qemu-system-aarch64";
    }
    machine = config->guest == DAK_VM_GUEST_X86_64 ? "q35" : "virt";
    video_device = config->guest == DAK_VM_GUEST_X86_64
        ? "virtio-vga" : "virtio-gpu-pci";
    keyboard_device = config->guest == DAK_VM_GUEST_X86_64
        ? "virtio-keyboard-pci" : "virtio-keyboard-device";
    tablet_device = config->guest == DAK_VM_GUEST_X86_64
        ? "virtio-tablet-pci" : "virtio-tablet-device";
    rng_device = config->guest == DAK_VM_GUEST_X86_64
        ? "virtio-rng-pci" : "virtio-rng-device";
    network_device = config->guest == DAK_VM_GUEST_X86_64
        ? "user,model=virtio-net-pci" : "user,model=virtio-net-device";
    disk_device = config->guest == DAK_VM_GUEST_X86_64
        ? "virtio-blk-pci,drive=vdisk" : "virtio-blk-device,drive=vdisk";

    if (!select_acceleration(config->guest, config->acceleration,
            command->acceleration_value, sizeof(command->acceleration_value),
            error, error_capacity)) {
        return 0;
    }

    if (snprintf(command->memory_value, sizeof(command->memory_value),
            "%u", config->memory_mib) < 0
        || snprintf(command->cpu_value, sizeof(command->cpu_value),
            "%u", config->vcpus) < 0) {
        return fail(error, error_capacity, "cannot format guest resource limits");
    }

    if (snprintf(command->machine_value, sizeof(command->machine_value),
            "%s,accel=%s", machine, command->acceleration_value) < 0) {
        return fail(error, error_capacity, "cannot format guest machine profile");
    }

    if (!add_arg(command, (char *)binary, error, error_capacity)
        || !add_arg(command, (char *)"-name", error, error_capacity)
        || !add_arg(command, (char *)"DAK-Test-Guest", error, error_capacity)
        || !add_arg(command, (char *)"-machine", error, error_capacity)
        || !add_arg(command, command->machine_value, error, error_capacity)
        || !add_arg(command, (char *)"-cpu", error, error_capacity)
        || !add_arg(command, (char *)"max", error, error_capacity)
        || !add_arg(command, (char *)"-m", error, error_capacity)
        || !add_arg(command, command->memory_value, error, error_capacity)
        || !add_arg(command, (char *)"-smp", error, error_capacity)
        || !add_arg(command, command->cpu_value, error, error_capacity)
        ) {
        return 0;
    }

    if (config->guest == DAK_VM_GUEST_X86_64) {
        if (!add_arg(command, (char *)"-cdrom", error, error_capacity)
            || !add_arg(command, (char *)config->iso_path, error, error_capacity)
            || !add_arg(command, (char *)"-boot", error, error_capacity)
            || !add_arg(command, (char *)"order=d", error, error_capacity)) {
            return 0;
        }
    } else {
        const int boot_written = snprintf(command->boot_drive_value,
            sizeof(command->boot_drive_value),
            "file=%s,format=raw,if=none,id=bootiso,media=cdrom,readonly=on",
            config->iso_path);
        if (boot_written < 0 || (size_t)boot_written >= sizeof(command->boot_drive_value)) {
            return fail(error, error_capacity, "ARM64 ISO path is too long");
        }
        if (!add_arg(command, (char *)"-drive", error, error_capacity)
            || !add_arg(command, command->boot_drive_value, error, error_capacity)
            || !add_arg(command, (char *)"-device", error, error_capacity)
            || !add_arg(command, (char *)"virtio-scsi-pci,id=scsi0", error, error_capacity)
            || !add_arg(command, (char *)"-device", error, error_capacity)
            || !add_arg(command, (char *)"scsi-cd,drive=bootiso,bus=scsi0.0,bootindex=1", error, error_capacity)) {
            return 0;
        }
    }

    if (config->firmware_path != NULL && config->firmware_path[0] != '\0') {
        if (!add_arg(command, (char *)"-bios", error, error_capacity)
            || !add_arg(command, (char *)config->firmware_path, error, error_capacity)) {
            return 0;
        }
    }

    if (config->disk_path != NULL && config->disk_path[0] != '\0') {
        const int written = snprintf(command->drive_value, sizeof(command->drive_value),
            "file=%s,format=qcow2,if=none,id=vdisk", config->disk_path);
        if (written < 0 || (size_t)written >= sizeof(command->drive_value)) {
            return fail(error, error_capacity, "disk path is too long");
        }
        if (!add_arg(command, (char *)"-drive", error, error_capacity)
            || !add_arg(command, command->drive_value, error, error_capacity)
            || !add_arg(command, (char *)"-device", error, error_capacity)
            || !add_arg(command, (char *)disk_device, error, error_capacity)) {
            return 0;
        }
    }

    if (!add_arg(command, (char *)"-device", error, error_capacity)
        || !add_arg(command, (char *)video_device, error, error_capacity)
        || !add_arg(command, (char *)"-device", error, error_capacity)
        || !add_arg(command, (char *)keyboard_device, error, error_capacity)
        || !add_arg(command, (char *)"-device", error, error_capacity)
        || !add_arg(command, (char *)tablet_device, error, error_capacity)
        || !add_arg(command, (char *)"-device", error, error_capacity)
        || !add_arg(command, (char *)rng_device, error, error_capacity)
        || !add_arg(command, (char *)"-nic", error, error_capacity)
        || !add_arg(command, (char *)(config->network_enabled ? network_device : "none"), error, error_capacity)
        || !add_arg(command, (char *)"-no-reboot", error, error_capacity)
        || !add_arg(command, (char *)"-serial", error, error_capacity)
        || !add_arg(command, (char *)"mon:stdio", error, error_capacity)) {
        return 0;
    }

    if (config->test_mode && !add_arg(command, (char *)"-snapshot", error, error_capacity)) {
        return 0;
    }

    command->argv[command->argc] = NULL;
    return 1;
}
