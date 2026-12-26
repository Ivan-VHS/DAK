#ifndef DAK_LANGUAGE_CONTRACT_H
#define DAK_LANGUAGE_CONTRACT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_LANGUAGE_CONTRACT_ABI_MAJOR 1u
#define DAK_LANGUAGE_CONTRACT_ABI_MINOR 1u
#define DAK_LANGUAGE_MODULE_NAME_MAX 48u

/* Language identifiers are stable contract values, not compiler guarantees. */
typedef enum dak_language_id {
    DAK_LANGUAGE_ASSEMBLY = 1,
    DAK_LANGUAGE_C11 = 2,
    DAK_LANGUAGE_REAPER = 3,
    DAK_LANGUAGE_RUST = 4,
    DAK_LANGUAGE_CPP20 = 5,
    DAK_LANGUAGE_PYTYLIKI = 6,
    DAK_LANGUAGE_PYTHON = 7,
    /* Appended in ABI minor 1; C and C11 are distinct language identities. */
    DAK_LANGUAGE_C = 8
} dak_language_id;

typedef enum dak_system_layer {
    DAK_LAYER_BOOTLOADER = 1,
    DAK_LAYER_CPU_CONTEXT = 2,
    DAK_LAYER_HAL = 3,
    DAK_LAYER_MONOLITHIC_KERNEL = 4,
    DAK_LAYER_MICROKERNEL_COMPONENTS = 5,
    DAK_LAYER_SCHEDULER = 6,
    DAK_LAYER_MEMORY = 7,
    DAK_LAYER_SYSCALL = 8,
    DAK_LAYER_USB_PCIE_NVME = 9,
    DAK_LAYER_GPU = 10,
    DAK_LAYER_FILESYSTEM = 11,
    DAK_LAYER_NETWORK = 12,
    DAK_LAYER_PROCESSES_SERVICES = 13,
    DAK_LAYER_COMPOSITOR_WM = 14,
    DAK_LAYER_MORA_DESKTOP = 15,
    DAK_LAYER_SYSTEM_UTILITIES = 16,
    DAK_LAYER_BUILD_TEST = 17,
    DAK_LAYER_GAME_RUNTIME = 18,
    DAK_LAYER_AI_INFRASTRUCTURE = 19
} dak_system_layer;

typedef enum dak_language_role {
    DAK_LANGUAGE_ROLE_UNSUPPORTED = 0,
    DAK_LANGUAGE_ROLE_PRIMARY = 1,
    DAK_LANGUAGE_ROLE_ADDITIONAL = 2
} dak_language_role;

typedef enum dak_language_maturity {
    DAK_LANGUAGE_SPECIFIED = 0,
    DAK_LANGUAGE_SOURCE_PRESENT = 1,
    DAK_LANGUAGE_HOST_TESTED = 2,
    DAK_LANGUAGE_TARGET_TESTED = 3,
    DAK_LANGUAGE_HARDWARE_QUALIFIED = 4
} dak_language_maturity;

typedef enum dak_target_architecture {
    DAK_TARGET_X86_64 = 1u << 0,
    DAK_TARGET_AARCH64 = 1u << 1,
    DAK_TARGET_ELBRUS = 1u << 2
} dak_target_architecture;

enum {
    DAK_LANGUAGE_FLAG_FREESTANDING = 1u << 0,
    DAK_LANGUAGE_FLAG_HOST_ONLY = 1u << 1,
    DAK_LANGUAGE_FLAG_DYNAMIC_LOAD = 1u << 2,
    DAK_LANGUAGE_FLAG_SANDBOXED = 1u << 3,
    DAK_LANGUAGE_FLAG_C_ABI = 1u << 4
};

#define DAK_LANGUAGE_KNOWN_FLAGS (\
    DAK_LANGUAGE_FLAG_FREESTANDING | DAK_LANGUAGE_FLAG_HOST_ONLY | \
    DAK_LANGUAGE_FLAG_DYNAMIC_LOAD | DAK_LANGUAGE_FLAG_SANDBOXED | \
    DAK_LANGUAGE_FLAG_C_ABI)

typedef enum dak_language_status {
    DAK_LANGUAGE_OK = 0,
    DAK_LANGUAGE_INVALID_ARGUMENT = 1,
    DAK_LANGUAGE_ABI_MISMATCH = 2,
    DAK_LANGUAGE_UNSUPPORTED_PAIR = 3,
    DAK_LANGUAGE_INVALID_DESCRIPTOR = 4,
    DAK_LANGUAGE_TARGET_MISMATCH = 5,
    DAK_LANGUAGE_MATURITY_INSUFFICIENT = 6,
    DAK_LANGUAGE_CAPABILITY_DENIED = 7,
    DAK_LANGUAGE_AUTHORITY_REQUIRED = 8,
    DAK_LANGUAGE_SIGNATURE_REQUIRED = 9,
    DAK_LANGUAGE_SANDBOX_REQUIRED = 10,
    DAK_LANGUAGE_KERNEL_DYNAMIC_LOAD_FORBIDDEN = 11,
    DAK_LANGUAGE_USER_DYNAMIC_LOAD_DISABLED = 12
} dak_language_status;

typedef struct dak_language_module_v1 {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint16_t language_id;
    uint16_t layer_id;
    uint16_t maturity;
    uint16_t reserved16;
    uint32_t target_architecture;
    uint32_t flags;
    uint64_t required_capabilities;
    uint64_t reserved64;
    char module_name[DAK_LANGUAGE_MODULE_NAME_MAX];
} dak_language_module_v1;

typedef struct dak_language_policy_v1 {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t target_architecture;
    uint16_t minimum_maturity;
    uint16_t reserved16;
    uint64_t granted_capabilities;
    bool operator_approved;
    bool signature_verified;
    bool allow_user_space_dynamic_load;
    uint8_t reserved8;
    uint32_t reserved32;
} dak_language_policy_v1;

/* Returns the declared role for a language/layer pair. */
dak_language_role dak_language_contract_role(
    dak_system_layer layer,
    dak_language_id language
);

/* Validates ABI version, fields, layer ownership and the bounded language matrix. */
dak_language_status dak_language_contract_validate(
    const dak_language_module_v1 *module
);

/*
 * Performs a policy preflight only. It does not load, compile or execute code.
 * Kernel/boot/driver dynamic loading is rejected in contract v1.
 */
dak_language_status dak_language_contract_preflight(
    const dak_language_module_v1 *module,
    const dak_language_policy_v1 *policy
);

#ifdef __cplusplus
}
#endif

#endif
