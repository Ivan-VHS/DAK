#include "language_contract.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_language_module_v1 make_module(
    dak_language_id language,
    dak_system_layer layer,
    uint16_t maturity,
    uint32_t flags
)
{
    dak_language_module_v1 module;
    (void)memset(&module, 0, sizeof(module));
    module.struct_size = (uint32_t)sizeof(module);
    module.abi_major = DAK_LANGUAGE_CONTRACT_ABI_MAJOR;
    module.abi_minor = DAK_LANGUAGE_CONTRACT_ABI_MINOR;
    module.language_id = (uint16_t)language;
    module.layer_id = (uint16_t)layer;
    module.maturity = maturity;
    module.target_architecture = DAK_TARGET_X86_64;
    module.flags = flags;
    (void)snprintf(module.module_name, sizeof(module.module_name), "%s", "contract-test");
    return module;
}

static dak_language_policy_v1 make_policy(void)
{
    dak_language_policy_v1 policy;
    (void)memset(&policy, 0, sizeof(policy));
    policy.struct_size = (uint32_t)sizeof(policy);
    policy.abi_major = DAK_LANGUAGE_CONTRACT_ABI_MAJOR;
    policy.abi_minor = DAK_LANGUAGE_CONTRACT_ABI_MINOR;
    policy.target_architecture = DAK_TARGET_X86_64;
    policy.minimum_maturity = DAK_LANGUAGE_HOST_TESTED;
    policy.granted_capabilities = UINT64_C(0x0f);
    return policy;
}

static void test_matrix_roles(void)
{
    assert(dak_language_contract_role(DAK_LAYER_BOOTLOADER, DAK_LANGUAGE_ASSEMBLY) == DAK_LANGUAGE_ROLE_PRIMARY);
    assert(dak_language_contract_role(DAK_LAYER_BOOTLOADER, DAK_LANGUAGE_C) == DAK_LANGUAGE_ROLE_ADDITIONAL);
    assert(dak_language_contract_role(DAK_LAYER_BOOTLOADER, DAK_LANGUAGE_C11) == DAK_LANGUAGE_ROLE_UNSUPPORTED);
    assert(dak_language_contract_role(DAK_LAYER_BOOTLOADER, DAK_LANGUAGE_RUST) == DAK_LANGUAGE_ROLE_UNSUPPORTED);
    assert(dak_language_contract_role(DAK_LAYER_USB_PCIE_NVME, DAK_LANGUAGE_C11) == DAK_LANGUAGE_ROLE_PRIMARY);
    assert(dak_language_contract_role(DAK_LAYER_USB_PCIE_NVME, DAK_LANGUAGE_RUST) == DAK_LANGUAGE_ROLE_PRIMARY);
    assert(dak_language_contract_role(DAK_LAYER_USB_PCIE_NVME, DAK_LANGUAGE_REAPER) == DAK_LANGUAGE_ROLE_ADDITIONAL);
    assert(dak_language_contract_role(DAK_LAYER_GPU, DAK_LANGUAGE_C) == DAK_LANGUAGE_ROLE_PRIMARY);
    assert(dak_language_contract_role(DAK_LAYER_GPU, DAK_LANGUAGE_RUST) == DAK_LANGUAGE_ROLE_PRIMARY);
    assert(dak_language_contract_role(DAK_LAYER_GPU, DAK_LANGUAGE_C11) == DAK_LANGUAGE_ROLE_UNSUPPORTED);
    assert(dak_language_contract_role(DAK_LAYER_AI_INFRASTRUCTURE, DAK_LANGUAGE_PYTHON) == DAK_LANGUAGE_ROLE_ADDITIONAL);
}

static void test_plain_c_gpu_module_uses_abi_minor_one(void)
{
    dak_language_module_v1 module = make_module(
        DAK_LANGUAGE_C, DAK_LAYER_GPU,
        DAK_LANGUAGE_SOURCE_PRESENT, DAK_LANGUAGE_FLAG_FREESTANDING
    );
    assert(module.language_id == 8u);
    assert(module.abi_minor == 1u);
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_OK);

    /* The same appended C identifier is used by the bootloader's C helper. */
    module = make_module(
        DAK_LANGUAGE_C, DAK_LAYER_BOOTLOADER,
        DAK_LANGUAGE_SOURCE_PRESENT, DAK_LANGUAGE_FLAG_FREESTANDING
    );
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_OK);

    module.abi_minor = 0u;
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_ABI_MISMATCH);
}

static void test_valid_static_module(void)
{
    dak_language_module_v1 module = make_module(
        DAK_LANGUAGE_REAPER, DAK_LAYER_FILESYSTEM,
        DAK_LANGUAGE_HOST_TESTED, DAK_LANGUAGE_FLAG_C_ABI
    );
    dak_language_policy_v1 policy = make_policy();
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_OK);
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_OK);
}

static void test_rejects_invalid_descriptor(void)
{
    dak_language_module_v1 module = make_module(
        DAK_LANGUAGE_C11, DAK_LAYER_HAL,
        DAK_LANGUAGE_SOURCE_PRESENT, 0u
    );
    module.reserved64 = 1u;
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_INVALID_DESCRIPTOR);
    module.reserved64 = 0u;
    module.flags = UINT32_C(0x80000000);
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_INVALID_DESCRIPTOR);
    module.flags = 0u;
    module.abi_major = 99u;
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_ABI_MISMATCH);
}

static void test_rejects_unsupported_pair(void)
{
    dak_language_module_v1 module = make_module(
        DAK_LANGUAGE_RUST, DAK_LAYER_BOOTLOADER,
        DAK_LANGUAGE_HARDWARE_QUALIFIED, 0u
    );
    assert(dak_language_contract_validate(&module) == DAK_LANGUAGE_UNSUPPORTED_PAIR);
}

static void test_policy_boundaries(void)
{
    dak_language_module_v1 module = make_module(
        DAK_LANGUAGE_C11, DAK_LAYER_HAL,
        DAK_LANGUAGE_HOST_TESTED, 0u
    );
    dak_language_policy_v1 policy = make_policy();

    policy.target_architecture = DAK_TARGET_AARCH64;
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_TARGET_MISMATCH);
    policy = make_policy();
    policy.minimum_maturity = DAK_LANGUAGE_TARGET_TESTED;
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_MATURITY_INSUFFICIENT);
    policy = make_policy();
    module.required_capabilities = UINT64_C(0x10);
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_CAPABILITY_DENIED);
}

static void test_kernel_dynamic_load_is_never_allowed(void)
{
    dak_language_module_v1 module = make_module(
        DAK_LANGUAGE_RUST, DAK_LAYER_GPU,
        DAK_LANGUAGE_HARDWARE_QUALIFIED, DAK_LANGUAGE_FLAG_DYNAMIC_LOAD |
        DAK_LANGUAGE_FLAG_SANDBOXED
    );
    dak_language_policy_v1 policy = make_policy();
    policy.minimum_maturity = DAK_LANGUAGE_SOURCE_PRESENT;
    policy.operator_approved = true;
    policy.signature_verified = true;
    policy.allow_user_space_dynamic_load = true;
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_KERNEL_DYNAMIC_LOAD_FORBIDDEN);
}

static void test_user_dynamic_load_requires_every_guard(void)
{
    dak_language_module_v1 module = make_module(
        DAK_LANGUAGE_CPP20, DAK_LAYER_GAME_RUNTIME,
        DAK_LANGUAGE_HOST_TESTED, DAK_LANGUAGE_FLAG_DYNAMIC_LOAD |
        DAK_LANGUAGE_FLAG_SANDBOXED
    );
    dak_language_policy_v1 policy = make_policy();
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_USER_DYNAMIC_LOAD_DISABLED);
    policy.allow_user_space_dynamic_load = true;
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_AUTHORITY_REQUIRED);
    policy.operator_approved = true;
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_SIGNATURE_REQUIRED);
    policy.signature_verified = true;
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_OK);
    module.flags &= ~(uint32_t)DAK_LANGUAGE_FLAG_SANDBOXED;
    assert(dak_language_contract_preflight(&module, &policy) == DAK_LANGUAGE_SANDBOX_REQUIRED);
}

int main(void)
{
    test_matrix_roles();
    test_plain_c_gpu_module_uses_abi_minor_one();
    test_valid_static_module();
    test_rejects_invalid_descriptor();
    test_rejects_unsupported_pair();
    test_policy_boundaries();
    test_kernel_dynamic_load_is_never_allowed();
    test_user_dynamic_load_requires_every_guard();
    puts("Duck language contract tests: PASS");
    return 0;
}
