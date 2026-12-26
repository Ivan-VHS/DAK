#include "language_contract.h"

#include <limits.h>
#include <string.h>

#define LANGUAGE_BIT(language) (UINT32_C(1) << ((uint32_t)(language) - UINT32_C(1)))
#define TARGET_MASK (DAK_TARGET_X86_64 | DAK_TARGET_AARCH64 | DAK_TARGET_ELBRUS)

static bool is_one_bit(uint32_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static bool has_language(uint32_t mask, dak_language_id language)
{
    if (language < DAK_LANGUAGE_ASSEMBLY || language > DAK_LANGUAGE_C) {
        return false;
    }
    return (mask & LANGUAGE_BIT(language)) != 0u;
}

static bool kernel_owned_layer(dak_system_layer layer)
{
    return layer >= DAK_LAYER_BOOTLOADER && layer <= DAK_LAYER_NETWORK;
}

dak_language_role dak_language_contract_role(
    dak_system_layer layer,
    dak_language_id language
)
{
    uint32_t primary = 0u;
    uint32_t additional = 0u;

    switch (layer) {
    case DAK_LAYER_BOOTLOADER:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_ASSEMBLY);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_C11);
        break;
    case DAK_LAYER_CPU_CONTEXT:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_ASSEMBLY);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        break;
    case DAK_LAYER_HAL:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_C11);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        break;
    case DAK_LAYER_MONOLITHIC_KERNEL:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_C11);
        break;
    case DAK_LAYER_MICROKERNEL_COMPONENTS:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        break;
    case DAK_LAYER_SCHEDULER:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_C11);
        break;
    case DAK_LAYER_MEMORY:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_C11) | LANGUAGE_BIT(DAK_LANGUAGE_ASSEMBLY);
        break;
    case DAK_LAYER_SYSCALL:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_ASSEMBLY);
        break;
    case DAK_LAYER_USB_PCIE_NVME:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_C11) | LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        break;
    case DAK_LAYER_GPU:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_C) | LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_ASSEMBLY);
        break;
    case DAK_LAYER_FILESYSTEM:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_C11);
        break;
    case DAK_LAYER_NETWORK:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER) | LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_C11);
        break;
    case DAK_LAYER_PROCESSES_SERVICES:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_REAPER) | LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_CPP20);
        break;
    case DAK_LAYER_COMPOSITOR_WM:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_CPP20);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        break;
    case DAK_LAYER_MORA_DESKTOP:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_CPP20);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        break;
    case DAK_LAYER_SYSTEM_UTILITIES:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_PYTYLIKI);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_REAPER);
        break;
    case DAK_LAYER_BUILD_TEST:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_PYTYLIKI);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_PYTHON);
        break;
    case DAK_LAYER_GAME_RUNTIME:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_CPP20);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        break;
    case DAK_LAYER_AI_INFRASTRUCTURE:
        primary = LANGUAGE_BIT(DAK_LANGUAGE_CPP20) | LANGUAGE_BIT(DAK_LANGUAGE_RUST);
        additional = LANGUAGE_BIT(DAK_LANGUAGE_PYTHON);
        break;
    default:
        return DAK_LANGUAGE_ROLE_UNSUPPORTED;
    }

    if (has_language(primary, language)) return DAK_LANGUAGE_ROLE_PRIMARY;
    if (has_language(additional, language)) return DAK_LANGUAGE_ROLE_ADDITIONAL;
    return DAK_LANGUAGE_ROLE_UNSUPPORTED;
}

static bool valid_module_name(const char name[DAK_LANGUAGE_MODULE_NAME_MAX])
{
    size_t i;
    if (name[0] == '\0') return false;
    for (i = 0u; i < DAK_LANGUAGE_MODULE_NAME_MAX; ++i) {
        const unsigned char value = (unsigned char)name[i];
        if (value == 0u) return true;
        if (value < 0x20u || value > 0x7eu) return false;
    }
    return false;
}

dak_language_status dak_language_contract_validate(
    const dak_language_module_v1 *module
)
{
    if (module == NULL) return DAK_LANGUAGE_INVALID_ARGUMENT;
    if (module->struct_size < (uint32_t)sizeof(*module)) {
        return DAK_LANGUAGE_INVALID_DESCRIPTOR;
    }
    if (module->abi_major != DAK_LANGUAGE_CONTRACT_ABI_MAJOR ||
        module->abi_minor > DAK_LANGUAGE_CONTRACT_ABI_MINOR) {
        return DAK_LANGUAGE_ABI_MISMATCH;
    }
    /* Language ID 8 was appended in ABI minor 1; v1.0 descriptors cannot use it. */
    if (module->language_id == DAK_LANGUAGE_C && module->abi_minor < 1u) {
        return DAK_LANGUAGE_ABI_MISMATCH;
    }
    if (module->language_id < DAK_LANGUAGE_ASSEMBLY ||
        module->language_id > DAK_LANGUAGE_PYTHON ||
        module->layer_id < DAK_LAYER_BOOTLOADER ||
        module->layer_id > DAK_LAYER_AI_INFRASTRUCTURE ||
        module->maturity > DAK_LANGUAGE_HARDWARE_QUALIFIED ||
        module->reserved16 != 0u || module->reserved64 != 0u ||
        (module->flags & ~(uint32_t)DAK_LANGUAGE_KNOWN_FLAGS) != 0u ||
        !is_one_bit(module->target_architecture) ||
        (module->target_architecture & TARGET_MASK) == 0u ||
        !valid_module_name(module->module_name)) {
        return DAK_LANGUAGE_INVALID_DESCRIPTOR;
    }
    if (dak_language_contract_role(
            (dak_system_layer)module->layer_id,
            (dak_language_id)module->language_id) == DAK_LANGUAGE_ROLE_UNSUPPORTED) {
        return DAK_LANGUAGE_UNSUPPORTED_PAIR;
    }
    if ((module->flags & DAK_LANGUAGE_FLAG_HOST_ONLY) != 0u &&
        kernel_owned_layer((dak_system_layer)module->layer_id)) {
        return DAK_LANGUAGE_INVALID_DESCRIPTOR;
    }
    if ((module->flags & DAK_LANGUAGE_FLAG_FREESTANDING) != 0u &&
        (module->flags & DAK_LANGUAGE_FLAG_HOST_ONLY) != 0u) {
        return DAK_LANGUAGE_INVALID_DESCRIPTOR;
    }
    return DAK_LANGUAGE_OK;
}

dak_language_status dak_language_contract_preflight(
    const dak_language_module_v1 *module,
    const dak_language_policy_v1 *policy
)
{
    dak_language_status status = dak_language_contract_validate(module);
    if (status != DAK_LANGUAGE_OK) return status;
    if (policy == NULL) return DAK_LANGUAGE_INVALID_ARGUMENT;

    if (policy->struct_size < (uint32_t)sizeof(*policy) ||
        policy->abi_major != DAK_LANGUAGE_CONTRACT_ABI_MAJOR ||
        policy->abi_minor > DAK_LANGUAGE_CONTRACT_ABI_MINOR ||
        policy->reserved16 != 0u || policy->reserved8 != 0u ||
        policy->reserved32 != 0u ||
        !is_one_bit(policy->target_architecture) ||
        (policy->target_architecture & TARGET_MASK) == 0u ||
        policy->minimum_maturity > DAK_LANGUAGE_HARDWARE_QUALIFIED) {
        return DAK_LANGUAGE_INVALID_DESCRIPTOR;
    }

    if (module->target_architecture != policy->target_architecture) {
        return DAK_LANGUAGE_TARGET_MISMATCH;
    }
    if (module->maturity < policy->minimum_maturity) {
        return DAK_LANGUAGE_MATURITY_INSUFFICIENT;
    }
    if ((module->required_capabilities & ~policy->granted_capabilities) != 0u) {
        return DAK_LANGUAGE_CAPABILITY_DENIED;
    }

    if ((module->flags & DAK_LANGUAGE_FLAG_DYNAMIC_LOAD) != 0u) {
        if (kernel_owned_layer((dak_system_layer)module->layer_id)) {
            return DAK_LANGUAGE_KERNEL_DYNAMIC_LOAD_FORBIDDEN;
        }
        if (!policy->allow_user_space_dynamic_load) {
            return DAK_LANGUAGE_USER_DYNAMIC_LOAD_DISABLED;
        }
        if (!policy->operator_approved) return DAK_LANGUAGE_AUTHORITY_REQUIRED;
        if (!policy->signature_verified) return DAK_LANGUAGE_SIGNATURE_REQUIRED;
        if ((module->flags & DAK_LANGUAGE_FLAG_SANDBOXED) == 0u) {
            return DAK_LANGUAGE_SANDBOX_REQUIRED;
        }
    }

    return DAK_LANGUAGE_OK;
}
