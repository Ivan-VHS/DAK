#ifndef DAK_VIRTUALIZATION_VM_MANAGER_H
#define DAK_VIRTUALIZATION_VM_MANAGER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_VM_MAX_ARGS 48
#define DAK_VM_ERROR_CAP 256

typedef enum dak_vm_guest {
    DAK_VM_GUEST_X86_64 = 1,
    DAK_VM_GUEST_AARCH64 = 2
} dak_vm_guest;

typedef enum dak_vm_acceleration {
    DAK_VM_ACCEL_AUTO = 0,
    DAK_VM_ACCEL_SOFTWARE = 1,
    DAK_VM_ACCEL_HARDWARE = 2
} dak_vm_acceleration;

typedef struct dak_vm_config {
    dak_vm_guest guest;
    dak_vm_acceleration acceleration;
    const char *qemu_binary;
    const char *iso_path;
    const char *disk_path;
    const char *firmware_path;
    unsigned int memory_mib;
    unsigned int vcpus;
    int network_enabled;
    int test_mode;
} dak_vm_config;

typedef struct dak_vm_command {
    size_t argc;
    char *argv[DAK_VM_MAX_ARGS];
    char memory_value[16];
    char cpu_value[16];
    char machine_value[64];
    char drive_value[2048];
    char boot_drive_value[2048];
    char acceleration_value[32];
} dak_vm_command;

/* Build a shell-free argv vector for a complete QEMU system-emulation guest. */
int dak_vm_build_qemu_argv(
    const dak_vm_config *config,
    dak_vm_command *command,
    char *error,
    size_t error_capacity
);

#ifdef __cplusplus
}
#endif

#endif
