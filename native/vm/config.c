#include "dak/vm/config.h"

#include <stddef.h>

dak_vm_validation_result_v1 dak_vm_validate_config_v1(const dak_vm_config_v1 *config)
{
    uint32_t minimum_memory;

    if (config == NULL) return DAK_VM_INVALID_NULL;
    if (config->struct_size != (uint32_t)sizeof(*config)) return DAK_VM_INVALID_SIZE;
    if (config->version != DAK_VM_CONFIG_VERSION_V1) return DAK_VM_INVALID_VERSION;
    if (config->kind != (uint32_t)DAK_VM_KIND_DESKTOP
        && config->kind != (uint32_t)DAK_VM_KIND_ANDROID_IMAGE) return DAK_VM_INVALID_KIND;
    if (config->architecture != (uint32_t)DAK_VM_ARCH_X86_64
        && config->architecture != (uint32_t)DAK_VM_ARCH_AARCH64) return DAK_VM_INVALID_ARCHITECTURE;

    minimum_memory = config->kind == (uint32_t)DAK_VM_KIND_ANDROID_IMAGE
        ? DAK_VM_ANDROID_MEMORY_MIN_MB : DAK_VM_MEMORY_MIN_MB;
    if (config->memory_mb < minimum_memory || config->memory_mb > DAK_VM_MEMORY_MAX_MB)
        return DAK_VM_INVALID_MEMORY;
    if (config->cpus < DAK_VM_CPU_MIN || config->cpus > DAK_VM_CPU_MAX)
        return DAK_VM_INVALID_CPU_COUNT;
    if (config->disk_bytes < DAK_VM_DISK_MIN_BYTES || config->disk_bytes > DAK_VM_DISK_MAX_BYTES)
        return DAK_VM_INVALID_DISK_SIZE;
    if (config->network_enabled > UINT32_C(1)) return DAK_VM_INVALID_NETWORK_FLAG;
    if (config->reserved != UINT32_C(0)) return DAK_VM_INVALID_RESERVED;

    return DAK_VM_VALID;
}
