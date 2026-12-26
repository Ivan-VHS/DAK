#include "vhs_polyglot_v2.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "failed: %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static vhs_polyglot_module_v2 make_module(const char *id, const char *language)
{
    vhs_polyglot_module_v2 module;
    memset(&module, 0, sizeof module);
    module.struct_size = (uint32_t)sizeof module;
    module.abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    module.abi_minor = VHS_POLYGLOT_V2_ABI_MINOR;
    module.flags = VHS_POLYGLOT_V2_FLAG_USER_MODE_ONLY |
                   VHS_POLYGLOT_V2_FLAG_RESTARTABLE;
    module.module_id.data = id;
    module.module_id.bytes = (uint32_t)strlen(id);
    module.module_version.data = "1.2.0";
    module.module_version.bytes = 5u;
    module.language_id.data = language;
    module.language_id.bytes = (uint32_t)strlen(language);
    module.language_version.data = "1.0";
    module.language_version.bytes = 3u;
    module.required_capabilities = VHS_POLYGLOT_V2_CAP_FILE_READ |
                                   VHS_POLYGLOT_V2_CAP_UI_RENDER;
    module.declared_effects = VHS_POLYGLOT_V2_EFFECT_READ_STORAGE |
                              VHS_POLYGLOT_V2_EFFECT_UI_RENDER;
    module.memory_limit_bytes = UINT64_C(8) * 1024u * 1024u;
    module.execution_budget_us = UINT64_C(250000);
    return module;
}

static vhs_polyglot_host_policy_v2 make_policy(void)
{
    vhs_polyglot_host_policy_v2 policy;
    memset(&policy, 0, sizeof policy);
    policy.struct_size = (uint32_t)sizeof policy;
    policy.abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    policy.abi_minor = VHS_POLYGLOT_V2_ABI_MINOR;
    policy.granted_capabilities = VHS_POLYGLOT_V2_CAP_FILE_READ |
                                  VHS_POLYGLOT_V2_CAP_UI_RENDER;
    policy.allowed_effects = VHS_POLYGLOT_V2_EFFECT_READ_STORAGE |
                             VHS_POLYGLOT_V2_EFFECT_UI_RENDER;
    policy.max_memory_bytes = UINT64_C(16) * 1024u * 1024u;
    policy.max_execution_budget_us = UINT64_C(500000);
    return policy;
}

static int test_negotiation(void)
{
    vhs_polyglot_module_v2 module = make_module("ivan-vhs.dak.mora.widget", "reaper");
    vhs_polyglot_host_policy_v2 policy = make_policy();
    vhs_polyglot_negotiated_v2 result;
    memset(&result, 0, sizeof result);
    result.struct_size = (uint32_t)sizeof result;

    CHECK(vhs_polyglot_v2_abi_major() == 2u);
    CHECK(vhs_polyglot_v2_abi_minor() == 0u);
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_OK);
    CHECK(result.status == VHS_POLYGLOT_V2_OK);
    CHECK(result.admitted_capabilities == module.required_capabilities);
    CHECK(result.admitted_effects == module.declared_effects);
    CHECK(result.memory_limit_bytes == module.memory_limit_bytes);
    CHECK(result.execution_budget_us == module.execution_budget_us);

    module.abi_major = 1u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_ABI_MISMATCH);
    module.abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    module.abi_minor = 1u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_ABI_MISMATCH);
    module.abi_minor = 0u;

    module.module_id.data = "bad/module";
    module.module_id.bytes = 10u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_INVALID_TEXT);
    module = make_module("ivan-vhs.dak.mora.widget", "not-a-language");
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_UNSUPPORTED_LANGUAGE);

    module = make_module("ivan-vhs.dak.mora.widget", "rust");
    module.required_capabilities |= VHS_POLYGLOT_V2_CAP_DEVICE_CONTROL;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_CAPABILITY_DENIED);
    module = make_module("ivan-vhs.dak.mora.widget", "pytyliki");
    module.declared_effects |= VHS_POLYGLOT_V2_EFFECT_NETWORK;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_E_EFFECT_CAPABILITY_MISMATCH);
    module.required_capabilities |= VHS_POLYGLOT_V2_CAP_NETWORK_CLIENT;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_E_CAPABILITY_DENIED);

    module = make_module("ivan-vhs.dak.mora.widget", "reaper");
    module.declared_effects |= VHS_POLYGLOT_V2_EFFECT_WRITE_STORAGE;
    policy.allowed_effects |= VHS_POLYGLOT_V2_EFFECT_WRITE_STORAGE;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_E_EFFECT_CAPABILITY_MISMATCH);
    module.required_capabilities |= VHS_POLYGLOT_V2_CAP_FILE_WRITE;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_E_CAPABILITY_DENIED);
    policy.granted_capabilities |= VHS_POLYGLOT_V2_CAP_FILE_WRITE;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_OK);

    module = make_module("ivan-vhs.dak.mora.widget", "c11");
    module.memory_limit_bytes = policy.max_memory_bytes + 1u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_MEMORY_LIMIT);
    module.memory_limit_bytes = 1024u;
    module.execution_budget_us = policy.max_execution_budget_us + 1u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_EXECUTION_LIMIT);

    module = make_module("ivan-vhs.dak.mora.widget", "cpp17");
    module.flags |= UINT32_C(1) << 15;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_UNKNOWN_FLAGS);
    module = make_module("ivan-vhs.dak.mora.widget", "x86_64-asm");
    module.reserved[1] = 1u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_RESERVED_NONZERO);

    module = make_module("ivan-vhs.dak.mora.widget", "reaper");
    module.struct_size = (uint32_t)sizeof module - 1u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) == VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL);
    CHECK(vhs_polyglot_v2_validate_and_negotiate(NULL, &policy, &result) == VHS_POLYGLOT_V2_E_NULL_ARGUMENT);
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, NULL) == VHS_POLYGLOT_V2_E_NULL_ARGUMENT);
    CHECK(strcmp(vhs_polyglot_v2_status_name(VHS_POLYGLOT_V2_E_CAPABILITY_DENIED), "capability_denied") == 0);
    CHECK(strcmp(vhs_polyglot_v2_status_name(VHS_POLYGLOT_V2_E_EFFECT_CAPABILITY_MISMATCH), "effect_capability_mismatch") == 0);
    CHECK(strcmp(vhs_polyglot_v2_status_name((vhs_polyglot_v2_status)999), "unknown_status") == 0);
    return 0;
}

static int test_effect_capability_map(void)
{
    static const struct {
        uint64_t effect;
        uint64_t capability;
    } mappings[] = {
        {VHS_POLYGLOT_V2_EFFECT_READ_STORAGE, VHS_POLYGLOT_V2_CAP_FILE_READ},
        {VHS_POLYGLOT_V2_EFFECT_WRITE_STORAGE, VHS_POLYGLOT_V2_CAP_FILE_WRITE},
        {VHS_POLYGLOT_V2_EFFECT_NETWORK, VHS_POLYGLOT_V2_CAP_NETWORK_CLIENT},
        {VHS_POLYGLOT_V2_EFFECT_DEVICE_IO, VHS_POLYGLOT_V2_CAP_DEVICE_CONTROL},
        {VHS_POLYGLOT_V2_EFFECT_PROCESS_SPAWN, VHS_POLYGLOT_V2_CAP_PROCESS_SPAWN},
        {VHS_POLYGLOT_V2_EFFECT_UI_RENDER, VHS_POLYGLOT_V2_CAP_UI_RENDER},
        {VHS_POLYGLOT_V2_EFFECT_AUDIO_OUTPUT, VHS_POLYGLOT_V2_CAP_AUDIO},
        {VHS_POLYGLOT_V2_EFFECT_AUDIO_CAPTURE, VHS_POLYGLOT_V2_CAP_AUDIO},
        {VHS_POLYGLOT_V2_EFFECT_SETTINGS_WRITE, VHS_POLYGLOT_V2_CAP_SETTINGS_WRITE}
    };
    vhs_polyglot_host_policy_v2 policy = make_policy();
    vhs_polyglot_module_v2 module =
        make_module("ivan-vhs.dak.effect.mapping", "reaper");
    vhs_polyglot_negotiated_v2 result;
    size_t i;

    policy.granted_capabilities = VHS_POLYGLOT_V2_KNOWN_CAPABILITIES;
    policy.allowed_effects = VHS_POLYGLOT_V2_KNOWN_EFFECTS;
    memset(&result, 0, sizeof result);
    result.struct_size = (uint32_t)sizeof result;

    for (i = 0u; i < sizeof mappings / sizeof mappings[0]; ++i) {
        module.declared_effects = mappings[i].effect;
        module.required_capabilities = 0u;
        CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
              VHS_POLYGLOT_V2_E_EFFECT_CAPABILITY_MISMATCH);
        module.required_capabilities = mappings[i].capability;
        CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
              VHS_POLYGLOT_V2_OK);
    }

    module.declared_effects = VHS_POLYGLOT_V2_EFFECT_READ_STORAGE;
    module.required_capabilities = VHS_POLYGLOT_V2_CAP_FILE_READ;
    module.language_id.data = "zig";
    module.language_id.bytes = 3u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_OK);
    module.language_id.data = "ada";
    module.language_id.bytes = 3u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_OK);
    module.language_id.data = "spark";
    module.language_id.bytes = 4u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_OK);

    module.declared_effects = UINT64_C(1) << 40;
    module.required_capabilities = 0u;
    CHECK(vhs_polyglot_v2_validate_and_negotiate(&module, &policy, &result) ==
          VHS_POLYGLOT_V2_E_INVALID_DESCRIPTOR);
    return 0;
}

static int test_registry(void)
{
    vhs_polyglot_registry_v2 registry;
    vhs_polyglot_record_v2 slots[2];
    vhs_polyglot_record_v2 found;
    vhs_polyglot_host_policy_v2 policy = make_policy();
    vhs_polyglot_module_v2 reaper = make_module("ivan-vhs.dak.mora.widget", "reaper");
    vhs_polyglot_module_v2 rust = make_module("ivan-vhs.dak.safe.adapter", "rust");

    memset(&registry, 0, sizeof registry);
    registry.struct_size = (uint32_t)sizeof registry;
    CHECK(vhs_polyglot_v2_registry_init(&registry, slots, 2u, &policy) == VHS_POLYGLOT_V2_OK);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 0u);
    CHECK(vhs_polyglot_v2_registry_register(&registry, &reaper) == VHS_POLYGLOT_V2_OK);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 1u);
    CHECK(vhs_polyglot_v2_registry_register(&registry, &reaper) == VHS_POLYGLOT_V2_E_DUPLICATE_MODULE);
    CHECK(vhs_polyglot_v2_registry_register(&registry, &rust) == VHS_POLYGLOT_V2_OK);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 2u);
    CHECK(vhs_polyglot_v2_registry_register(&registry, &reaper) == VHS_POLYGLOT_V2_E_REGISTRY_FULL);

    memset(&found, 0, sizeof found);
    found.struct_size = (uint32_t)sizeof found;
    CHECK(vhs_polyglot_v2_registry_find(&registry, "ivan-vhs.dak.safe.adapter", 25u, &found) == VHS_POLYGLOT_V2_OK);
    CHECK(strcmp(found.language_id, "rust") == 0);
    CHECK(strcmp(found.module_version, "1.2.0") == 0);
    CHECK(vhs_polyglot_v2_registry_find(&registry, "missing.module", 14u, &found) == VHS_POLYGLOT_V2_E_NOT_FOUND);
    CHECK(vhs_polyglot_v2_registry_unregister(&registry, "ivan-vhs.dak.mora.widget", 24u) == VHS_POLYGLOT_V2_OK);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 1u);
    CHECK(vhs_polyglot_v2_registry_unregister(&registry, "ivan-vhs.dak.mora.widget", 24u) == VHS_POLYGLOT_V2_E_NOT_FOUND);
    vhs_polyglot_v2_registry_clear(&registry);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 0u);
    CHECK(vhs_polyglot_v2_registry_register(&registry, &rust) == VHS_POLYGLOT_V2_OK);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 1u);
    registry.count = registry.capacity + 1u;
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 0u);
    registry.count = 1u;
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 1u);
    return 0;
}

static int test_registry_enumeration_and_policy(void)
{
    vhs_polyglot_registry_v2 registry;
    vhs_polyglot_record_v2 slots[4];
    vhs_polyglot_record_v2 found;
    vhs_polyglot_host_policy_v2 initial_policy = make_policy();
    vhs_polyglot_host_policy_v2 reduced_policy;
    vhs_polyglot_module_v2 strict =
        make_module("ivan-vhs.dak.strict", "reaper");
    vhs_polyglot_module_v2 minimal =
        make_module("ivan-vhs.dak.minimal", "rust");
    uint32_t removed = 99u;

    minimal.required_capabilities = VHS_POLYGLOT_V2_CAP_FILE_READ;
    minimal.declared_effects = VHS_POLYGLOT_V2_EFFECT_READ_STORAGE;
    minimal.memory_limit_bytes = UINT64_C(4) * 1024u * 1024u;
    minimal.execution_budget_us = 200000u;

    memset(&registry, 0, sizeof registry);
    registry.struct_size = (uint32_t)sizeof registry;
    CHECK(vhs_polyglot_v2_registry_init(&registry, slots, 4u,
                                        &initial_policy) == VHS_POLYGLOT_V2_OK);
    CHECK(vhs_polyglot_v2_registry_register(&registry, &strict) == VHS_POLYGLOT_V2_OK);
    CHECK(vhs_polyglot_v2_registry_register(&registry, &minimal) == VHS_POLYGLOT_V2_OK);

    memset(&found, 0, sizeof found);
    found.struct_size = (uint32_t)sizeof found;
    CHECK(vhs_polyglot_v2_registry_get_at(&registry, 0u, &found) == VHS_POLYGLOT_V2_OK);
    CHECK(strcmp(found.module_id, "ivan-vhs.dak.strict") == 0);
    CHECK(vhs_polyglot_v2_registry_get_at(&registry, 1u, &found) == VHS_POLYGLOT_V2_OK);
    CHECK(strcmp(found.module_id, "ivan-vhs.dak.minimal") == 0);
    CHECK(vhs_polyglot_v2_registry_get_at(&registry, 2u, &found) == VHS_POLYGLOT_V2_E_NOT_FOUND);

    reduced_policy = make_policy();
    reduced_policy.granted_capabilities = VHS_POLYGLOT_V2_CAP_FILE_READ;
    reduced_policy.allowed_effects = VHS_POLYGLOT_V2_EFFECT_READ_STORAGE;
    reduced_policy.max_memory_bytes = UINT64_C(4) * 1024u * 1024u;
    reduced_policy.max_execution_budget_us = 200000u;

    CHECK(vhs_polyglot_v2_registry_apply_policy(&registry, &reduced_policy,
                                                &removed) == VHS_POLYGLOT_V2_OK);
    CHECK(removed == 1u);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 1u);
    CHECK(vhs_polyglot_v2_registry_get_at(&registry, 0u, &found) == VHS_POLYGLOT_V2_OK);
    CHECK(strcmp(found.module_id, "ivan-vhs.dak.minimal") == 0);

    reduced_policy.max_memory_bytes = UINT64_C(2) * 1024u * 1024u;
    reduced_policy.max_execution_budget_us = 100000u;
    CHECK(vhs_polyglot_v2_registry_apply_policy(&registry, &reduced_policy,
                                                &removed) == VHS_POLYGLOT_V2_OK);
    CHECK(removed == 1u);
    CHECK(vhs_polyglot_v2_registry_count(&registry) == 0u);
    CHECK(vhs_polyglot_v2_registry_apply_policy(&registry, &reduced_policy,
                                                NULL) == VHS_POLYGLOT_V2_E_NULL_ARGUMENT);
    return 0;
}


static int test_language_identifiers(void)
{
    static const char *const ids[] = {
        "c11", "cpp17", "rust", "reaper", "pytyliki", "x86_64-asm",
        "python", "csharp", "typescript", "qml", "lua", "zig", "odin",
        "dart", "glsl", "ada", "spark"
    };
    size_t i;
    for (i = 0u; i < sizeof ids / sizeof ids[0]; ++i) {
        CHECK(vhs_polyglot_v2_language_supported(ids[i], (uint32_t)strlen(ids[i])) == 1);
    }
    CHECK(vhs_polyglot_v2_language_supported(NULL, 3u) == 0);
    CHECK(vhs_polyglot_v2_language_supported("c11", 0u) == 0);
    CHECK(vhs_polyglot_v2_language_supported("C11", 3u) == 0);
    CHECK(vhs_polyglot_v2_language_supported("qml!", 4u) == 0);
    CHECK(vhs_polyglot_v2_language_supported("unknown", 7u) == 0);
    return 0;
}

int main(void)
{
    CHECK(test_language_identifiers() == 0);
    CHECK(test_negotiation() == 0);
    CHECK(test_effect_capability_map() == 0);
    CHECK(test_registry() == 0);
    CHECK(test_registry_enumeration_and_policy() == 0);
    return 0;
}
