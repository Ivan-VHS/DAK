#ifndef DAK_VM_CONFIG_H
#define DAK_VM_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_VM_CONFIG_VERSION_V1 UINT32_C(1)
#define DAK_VM_MEMORY_MIN_MB UINT32_C(1024)
#define DAK_VM_MEMORY_MAX_MB UINT32_C(65536)
#define DAK_VM_ANDROID_MEMORY_MIN_MB UINT32_C(2048)
#define DAK_VM_CPU_MIN UINT32_C(1)
#define DAK_VM_CPU_MAX UINT32_C(32)
#define DAK_VM_DISK_MIN_BYTES UINT64_C(8589934592)
#define DAK_VM_DISK_MAX_BYTES UINT64_C(4398046511104)

typedef enum dak_vm_kind_v1 {
    DAK_VM_KIND_DESKTOP = 1,
    DAK_VM_KIND_ANDROID_IMAGE = 2
} dak_vm_kind_v1;

typedef enum dak_vm_architecture_v1 {
    DAK_VM_ARCH_X86_64 = 1,
    DAK_VM_ARCH_AARCH64 = 2
} dak_vm_architecture_v1;

typedef enum dak_vm_validation_result_v1 {
    DAK_VM_VALID = 0,
    DAK_VM_INVALID_NULL = 1,
    DAK_VM_INVALID_SIZE = 2,
    DAK_VM_INVALID_VERSION = 3,
    DAK_VM_INVALID_KIND = 4,
    DAK_VM_INVALID_ARCHITECTURE = 5,
    DAK_VM_INVALID_MEMORY = 6,
    DAK_VM_INVALID_CPU_COUNT = 7,
    DAK_VM_INVALID_DISK_SIZE = 8,
    DAK_VM_INVALID_NETWORK_FLAG = 9,
    DAK_VM_INVALID_RESERVED = 10
} dak_vm_validation_result_v1;

typedef struct dak_vm_config_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t kind;
    uint32_t architecture;
    uint32_t memory_mb;
    uint32_t cpus;
    uint64_t disk_bytes;
    uint32_t network_enabled;
    uint32_t reserved;
} dak_vm_config_v1;

dak_vm_validation_result_v1 dak_vm_validate_config_v1(const dak_vm_config_v1 *config);

#ifdef __cplusplus
}
#endif

#endif
