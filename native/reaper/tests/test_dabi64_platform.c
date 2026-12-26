#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/platform/platform.h"
#include "dak/reaper/dabi64_platform.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TestDabiHost {
    DakDabi64PlatformCallV1 call;
    size_t allocations;
    size_t releases;
} TestDabiHost;

static void *test_allocate(void *context, uint64_t size, uint64_t alignment) {
    TestDabiHost *state = (TestDabiHost *)context;
    (void)alignment;
    if (state == NULL || size == 0u || size > (uint64_t)SIZE_MAX) return NULL;
    void *memory = malloc((size_t)size);
    if (memory != NULL) ++state->allocations;
    return memory;
}

static void test_release(void *context, void *allocation) {
    TestDabiHost *state = (TestDabiHost *)context;
    if (state != NULL && allocation != NULL) {
        ++state->releases;
        free(allocation);
    }
}

static void test_log(void *context, uint32_t level,
                     const char *message, uint64_t length) {
    (void)context;
    (void)level;
    (void)message;
    (void)length;
}

static DakDabi64Value integer_argument(uint64_t value) {
    DakDabi64Value result = {0};
    result.kind = DAK_DABI64_VALUE_I64;
    memcpy(&result.payload, &value, sizeof(value));
    return result;
}

static DakDabi64Status invoke_platform(
    const DakDabi64HostV1 *host,
    DakPlatformDomainV1 domain,
    uint64_t request_id,
    uint64_t sequence,
    DakDabi64Value *result
) {
    const DakDabi64Value arguments[3] = {
        integer_argument((uint64_t)domain),
        integer_argument(request_id),
        integer_argument(sequence)
    };
    return dak_dabi64_invoke(
        host, dak_dabi64_platform_module_v1(), arguments, 3u, result);
}

static void issue_domain_capability(
    dak_capability_ledger *ledger,
    dak_capability_principal kernel_authority,
    dak_capability_principal caller,
    DakPlatformDomainV1 domain,
    dak_capability_handle *out_handle
) {
    dak_capability_grant grant = {0};
    grant.resource_type = DAK_RESOURCE_PLATFORM_INFO;
    grant.object_id = dak_platform_domain_object_id(domain);
    grant.object_generation = DAK_PLATFORM_PROVIDER_OBJECT_GENERATION;
    grant.rights = DAK_CAP_READ | DAK_CAP_OBSERVE;
    grant.range_begin = 0u;
    grant.range_end = sizeof(DakPlatformSnapshotV1);
    grant.byte_quota = (uint64_t)sizeof(DakPlatformSnapshotV1) * 8u;
    grant.operation_quota = 8u;
    grant.expires_at = UINT64_MAX;
    assert(grant.object_id != 0u);
    assert(dak_capability_issue_root(
        ledger, kernel_authority, caller, &grant, 1u, out_handle) ==
        DAK_CAPABILITY_OK);
}

static void test_native_providers_and_dabi64_dispatch(void) {
    static dak_capability_ledger ledger;
    const dak_capability_principal kernel_authority = {1u, 1u};
    const dak_capability_principal caller = {2u, 1u};
    DAK_frame_allocator memory = {0};
    const DAK_memory_region memory_map[2] = {
        {UINT64_C(0x1000), UINT64_C(0xff000), DAK_MEMORY_USABLE, 0u},
        {UINT64_C(0x100000), UINT64_C(0x800000), DAK_MEMORY_USABLE, 0u}
    };
    dak_net_firewall firewall = {0};
    dak_net_firewall_rule_v1 firewall_rules[8] = {{0}};
    DakServiceRegistryV1 services = {0};
    DakConfigStoreV1 configuration = {0};
    DakPlatformBootEvidenceV1 boot = {
        DAK_PLATFORM_ABI_VERSION,
        (uint32_t)sizeof(DakPlatformBootEvidenceV1),
        1u,
        DAK_PLATFORM_FIRMWARE_UEFI,
        DAK_PLATFORM_BOOT_STAGE_KERNEL,
        1u,
        1u,
        1u,
        12u
    };
    DakPlatformProvidersV1 providers = {
        DAK_PLATFORM_ABI_VERSION,
        (uint32_t)sizeof(DakPlatformProvidersV1),
        7u,
        NULL,
        NULL,
        NULL,
        &boot,
        &memory,
        &firewall,
        &services,
        &configuration
    };
    DakPlatformAuthorityV1 authority = {0};
    DakPlatformCapabilityBindingV1 bindings[5] = {{0}};
    dak_capability_handle boot_handle = {0};
    dak_capability_handle memory_handle = {0};
    dak_capability_handle network_handle = {0};
    dak_capability_handle services_handle = {0};
    dak_capability_handle configuration_handle = {0};
    TestDabiHost test_host = {0};
    const DakDabi64HostV1 host = {
        DAK_DABI64_ABI_VERSION,
        (uint32_t)sizeof(DakDabi64HostV1),
        &test_host,
        test_allocate,
        test_release,
        test_log
    };
    DakDabi64Value result = {0};
    DakPlatformSnapshotV1 snapshot = {0};

    assert(dak_capability_ledger_init(
        &ledger, 1u, kernel_authority, NULL) == DAK_CAPABILITY_OK);
    assert(DAK_frame_allocator_init(
        &memory, memory_map, 2u, UINT64_C(0x100000)) ==
        DAK_FRAME_ALLOCATOR_OK);
    assert(DAK_frame_allocator_accounting_valid(&memory));
    assert(dak_net_firewall_init(&firewall, firewall_rules, 8u) ==
           DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_validate(&firewall) == DAK_NET_FIREWALL_OK);

    assert(dak_service_registry_init(&services) == DAK_SERVICE_OK);
    assert(dak_service_registry_register(
        &services, 100u, "system.settings", DAK_SERVICE_FLAG_SYSTEM_APP, 0u) ==
        DAK_SERVICE_OK);
    assert(dak_service_registry_register(
        &services, 200u, "network.manager", DAK_SERVICE_FLAG_SYSTEM_APP, UINT64_C(1)) ==
        DAK_SERVICE_OK);
    assert(dak_service_registry_register(
        &services, 300u, "system.journal", 0u, UINT64_C(3)) ==
        DAK_SERVICE_OK);
    assert(dak_service_registry_transition(
        &services, 200u, DAK_SERVICE_STARTING) ==
        DAK_SERVICE_DEPENDENCY_NOT_READY);
    assert(dak_service_registry_transition(
        &services, 100u, DAK_SERVICE_STARTING) == DAK_SERVICE_OK);
    assert(dak_service_registry_transition(
        &services, 100u, DAK_SERVICE_RUNNING) == DAK_SERVICE_OK);
    assert(dak_service_registry_transition(
        &services, 200u, DAK_SERVICE_STARTING) == DAK_SERVICE_OK);
    assert(dak_service_registry_transition(
        &services, 200u, DAK_SERVICE_RUNNING) == DAK_SERVICE_OK);
    assert(dak_service_registry_transition(
        &services, 300u, DAK_SERVICE_STARTING) == DAK_SERVICE_OK);
    assert(dak_service_registry_transition(
        &services, 300u, DAK_SERVICE_RUNNING) == DAK_SERVICE_OK);
    for (uint32_t attempt = 0u; attempt < 3u; ++attempt) {
        assert(dak_service_registry_transition(
            &services, 200u, DAK_SERVICE_FAILED) == DAK_SERVICE_OK);
        assert(dak_service_registry_transition(
            &services, 200u, DAK_SERVICE_STARTING) == DAK_SERVICE_OK);
        assert(dak_service_registry_transition(
            &services, 200u, DAK_SERVICE_RUNNING) == DAK_SERVICE_OK);
    }
    uint64_t service_metrics[6] = {0};
    assert(dak_service_registry_snapshot(&services, service_metrics) == DAK_SERVICE_OK);
    assert(service_metrics[0] == 3u && service_metrics[1] == 3u);
    assert(service_metrics[2] == 0u && service_metrics[3] == 0u);
    assert(service_metrics[4] == 1u && service_metrics[5] == 2u);

    assert(dak_config_store_init(&configuration) == DAK_CONFIG_OK);
    static const char theme_value[] = "duck-noir";
    uint64_t theme_revision = 0u;
    uint64_t dpi_revision = 0u;
    const uint64_t dpi_value = 1250u;
    assert(dak_config_store_set(
        &configuration, "profile.default.theme", DAK_CONFIG_VALUE_TEXT,
        theme_value, sizeof(theme_value) - 1u, 0u, &theme_revision) ==
        DAK_CONFIG_OK);
    assert(theme_revision == 1u);
    assert(dak_config_store_set(
        &configuration, "system.dpi.scale", DAK_CONFIG_VALUE_U64,
        &dpi_value, sizeof(dpi_value), 0u, &dpi_revision) == DAK_CONFIG_OK);
    assert(dpi_revision == 1u);
    assert(dak_config_store_set(
        &configuration, "profile.default.theme", DAK_CONFIG_VALUE_TEXT,
        theme_value, sizeof(theme_value) - 1u, 0u, NULL) ==
        DAK_CONFIG_REVISION_CONFLICT);
    DakConfigValueTypeV1 theme_type = (DakConfigValueTypeV1)0u;
    const uint8_t *theme_read = NULL;
    size_t theme_bytes = 0u;
    uint64_t read_revision = 0u;
    assert(dak_config_store_get(
        &configuration, "profile.default.theme", &theme_type,
        &theme_read, &theme_bytes, &read_revision) == DAK_CONFIG_OK);
    assert(theme_type == DAK_CONFIG_VALUE_TEXT && theme_bytes == 8u);
    assert(memcmp(theme_read, theme_value, theme_bytes) == 0);
    assert(read_revision == theme_revision);
    uint64_t configuration_metrics[6] = {0};
    assert(dak_config_store_snapshot(&configuration, configuration_metrics) ==
           DAK_CONFIG_OK);
    assert(configuration_metrics[0] == DAK_CONFIG_STORE_ABI_VERSION);
    assert(configuration_metrics[1] == 2u && configuration_metrics[2] == 2u);
    assert(configuration_metrics[3] == 0u && configuration_metrics[4] == 1u);
    assert(configuration_metrics[5] == 2u);

    assert(dak_platform_provider_read_snapshot(
        &providers, DAK_PLATFORM_DOMAIN_BOOT, &snapshot) == DAK_PLATFORM_OK);
    assert(snapshot.metric_count == 7u && snapshot.metrics[0] == 1u);
    assert(dak_platform_provider_read_snapshot(
        &providers, DAK_PLATFORM_DOMAIN_MEMORY, &snapshot) == DAK_PLATFORM_OK);
    assert(snapshot.metric_count == 6u && snapshot.metrics[5] == DAK_FRAME_PAGE_SIZE);
    assert(dak_platform_provider_read_snapshot(
        &providers, DAK_PLATFORM_DOMAIN_NETWORK, &snapshot) == DAK_PLATFORM_OK);
    assert(snapshot.metric_count == 6u && snapshot.metrics[5] == 1u);
    assert(dak_platform_provider_read_snapshot(
        &providers, DAK_PLATFORM_DOMAIN_SERVICES, &snapshot) == DAK_PLATFORM_OK);
    assert(snapshot.metric_count == 6u && snapshot.metrics[0] == 3u);
    assert(snapshot.metrics[1] == 3u && snapshot.metrics[4] == 1u);
    assert(dak_platform_provider_read_snapshot(
        &providers, DAK_PLATFORM_DOMAIN_CONFIGURATION, &snapshot) ==
        DAK_PLATFORM_OK);
    assert(snapshot.metric_count == 6u && snapshot.metrics[1] == 2u);
    assert(snapshot.metrics[2] == 2u && snapshot.metrics[4] == 1u);
    assert(dak_platform_provider_read_snapshot(
        &providers, DAK_PLATFORM_DOMAIN_GAMING, &snapshot) ==
        DAK_PLATFORM_UNSUPPORTED_DOMAIN);

    issue_domain_capability(&ledger, kernel_authority, caller,
                            DAK_PLATFORM_DOMAIN_BOOT, &boot_handle);
    issue_domain_capability(&ledger, kernel_authority, caller,
                            DAK_PLATFORM_DOMAIN_MEMORY, &memory_handle);
    issue_domain_capability(&ledger, kernel_authority, caller,
                            DAK_PLATFORM_DOMAIN_NETWORK, &network_handle);
    issue_domain_capability(&ledger, kernel_authority, caller,
                            DAK_PLATFORM_DOMAIN_SERVICES, &services_handle);
    issue_domain_capability(&ledger, kernel_authority, caller,
                            DAK_PLATFORM_DOMAIN_CONFIGURATION, &configuration_handle);

    bindings[0].domain = DAK_PLATFORM_DOMAIN_BOOT;
    bindings[0].active = 1u;
    bindings[0].handle = boot_handle;
    bindings[1].domain = DAK_PLATFORM_DOMAIN_MEMORY;
    bindings[1].active = 1u;
    bindings[1].handle = memory_handle;
    bindings[2].domain = DAK_PLATFORM_DOMAIN_NETWORK;
    bindings[2].active = 1u;
    bindings[2].handle = network_handle;
    bindings[3].domain = DAK_PLATFORM_DOMAIN_SERVICES;
    bindings[3].active = 1u;
    bindings[3].handle = services_handle;
    bindings[4].domain = DAK_PLATFORM_DOMAIN_CONFIGURATION;
    bindings[4].active = 1u;
    bindings[4].handle = configuration_handle;

    authority.abi_version = DAK_PLATFORM_ABI_VERSION;
    authority.struct_size = (uint32_t)sizeof(authority);
    authority.ledger = &ledger;
    authority.caller = caller;
    authority.monotonic_now = 2u;
    authority.binding_count = 5u;
    memcpy(authority.bindings, bindings, sizeof(bindings));

    test_host.call.abi_version = DAK_DABI64_PLATFORM_MODULE_ABI;
    test_host.call.struct_size = (uint32_t)sizeof(test_host.call);
    test_host.call.authority = &authority;
    test_host.call.providers = &providers;

    assert(dak_dabi64_validate_module(dak_dabi64_platform_module_v1()) ==
           DAK_DABI64_OK);
    assert(strcmp(dak_dabi64_platform_module_v1()->name,
                  "duck.platform.snapshot.read") == 0);

    assert(invoke_platform(&host, DAK_PLATFORM_DOMAIN_BOOT, 11u, 1u, &result) ==
           DAK_DABI64_OK);
    assert(result.kind == DAK_DABI64_VALUE_ARRAY_I64);
    assert(result.flags == DAK_DABI64_VALUE_OWNED);
    assert(result.length == DAK_DABI64_PLATFORM_RESULT_I64_COUNT);
    const int64_t *encoded = (const int64_t *)(uintptr_t)result.payload;
    assert(encoded[0] == (int64_t)DAK_PLATFORM_ABI_VERSION);
    assert(encoded[1] == (int64_t)DAK_PLATFORM_DOMAIN_BOOT);
    assert(encoded[2] == 11 && encoded[4] == 7);
    assert(encoded[5] == 1 && encoded[6] == DAK_PLATFORM_FIRMWARE_UEFI);
    dak_dabi64_value_release(&host, &result);

    assert(invoke_platform(&host, DAK_PLATFORM_DOMAIN_MEMORY, 12u, 1u, &result) ==
           DAK_DABI64_OK);
    encoded = (const int64_t *)(uintptr_t)result.payload;
    assert(encoded[1] == (int64_t)DAK_PLATFORM_DOMAIN_MEMORY);
    assert(encoded[4] == 6);
    assert(encoded[5] > 0 && encoded[5] == encoded[6] + encoded[7]);
    assert(encoded[10] == (int64_t)DAK_FRAME_PAGE_SIZE);
    dak_dabi64_value_release(&host, &result);

    assert(invoke_platform(&host, DAK_PLATFORM_DOMAIN_NETWORK, 13u, 1u, &result) ==
           DAK_DABI64_OK);
    encoded = (const int64_t *)(uintptr_t)result.payload;
    assert(encoded[1] == (int64_t)DAK_PLATFORM_DOMAIN_NETWORK);
    assert(encoded[4] == 6 && encoded[10] == 1);
    dak_dabi64_value_release(&host, &result);

    assert(invoke_platform(&host, DAK_PLATFORM_DOMAIN_SERVICES, 18u, 1u, &result) ==
           DAK_DABI64_OK);
    encoded = (const int64_t *)(uintptr_t)result.payload;
    assert(encoded[1] == (int64_t)DAK_PLATFORM_DOMAIN_SERVICES);
    assert(encoded[4] == 6 && encoded[5] == 3 && encoded[6] == 3);
    assert(encoded[9] == 1 && encoded[10] == 2);
    dak_dabi64_value_release(&host, &result);

    assert(invoke_platform(
        &host, DAK_PLATFORM_DOMAIN_CONFIGURATION, 19u, 1u, &result) ==
        DAK_DABI64_OK);
    encoded = (const int64_t *)(uintptr_t)result.payload;
    assert(encoded[1] == (int64_t)DAK_PLATFORM_DOMAIN_CONFIGURATION);
    assert(encoded[4] == 6 && encoded[5] == 1 && encoded[6] == 2);
    assert(encoded[7] == 2 && encoded[8] == 0 && encoded[9] == 1);
    dak_dabi64_value_release(&host, &result);

    /* Removing the process-owned binding denies the request before provider access. */
    DakPlatformAuthorityV1 without_network = authority;
    without_network.bindings[2].active = 0u;
    test_host.call.authority = &without_network;
    assert(invoke_platform(&host, DAK_PLATFORM_DOMAIN_NETWORK, 14u, 2u, &result) ==
           DAK_DABI64_EXECUTION_ERROR);
    test_host.call.authority = &authority;

    /* Failed native validation aborts the quota reservation and still consumes sequence 2. */
    const uint64_t saved_total = memory.total_pages;
    memory.total_pages = saved_total + 1u;
    assert(invoke_platform(&host, DAK_PLATFORM_DOMAIN_MEMORY, 15u, 2u, &result) ==
           DAK_DABI64_EXECUTION_ERROR);
    memory.total_pages = saved_total;

    /* The next sequence proves the abort refunded quota without replaying the request. */
    assert(invoke_platform(&host, DAK_PLATFORM_DOMAIN_MEMORY, 16u, 3u, &result) ==
           DAK_DABI64_OK);
    dak_dabi64_value_release(&host, &result);

    /* The registered DABI64 syscall path performs an outer System ABI check
       before the module repeats domain capability admission in the ledger. */
    DakDabi64PlatformSystemContextV1 system_context = {0};
    system_context.platform_call = test_host.call;
    system_context.allocation_context = &test_host;
    system_context.allocate = test_allocate;
    system_context.release = test_release;
    system_context.log = test_log;
    DakSystemHost system_host = {
        DAK_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(DakSystemHost),
        DAK_SYSTEM_CAP_PLATFORM_READ,
        &system_context,
        dak_dabi64_platform_system_dispatch
    };
    const DakDabi64PlatformRequestV1 request = {
        DAK_DABI64_PLATFORM_MODULE_ABI,
        (uint32_t)sizeof(DakDabi64PlatformRequestV1),
        DAK_PLATFORM_DOMAIN_MEMORY,
        0u,
        17u,
        4u
    };
    int64_t system_output[DAK_DABI64_PLATFORM_RESULT_I64_COUNT] = {0};
    size_t system_output_bytes = 0u;
    DakSystemError system_error = {0};
    assert(dak_system_operation_find(DAK_SYSTEM_PLATFORM_SNAPSHOT_READ) != NULL);
    assert(dak_system_invoke(
        &system_host,
        DAK_SYSTEM_PLATFORM_SNAPSHOT_READ,
        &request,
        sizeof(request),
        system_output,
        sizeof(system_output),
        &system_output_bytes,
        &system_error) == DAK_SYSTEM_OK);
    assert(system_output_bytes == sizeof(system_output));
    assert(system_output[1] == DAK_PLATFORM_DOMAIN_MEMORY);
    assert(system_output[2] == 17 && system_output[4] == 6);

    /* The generic System ABI may receive an unaligned byte buffer. The adapter
       must copy it to aligned local storage before reading its fixed-width fields. */
    uint8_t unaligned_request[sizeof(request) + 1u];
    memcpy(unaligned_request + 1u, &request, sizeof(request));
    DakDabi64PlatformRequestV1 unaligned_source = request;
    unaligned_source.request_id = 18u;
    unaligned_source.sequence = 5u;
    memcpy(unaligned_request + 1u, &unaligned_source, sizeof(unaligned_source));
    assert(dak_system_invoke(
        &system_host,
        DAK_SYSTEM_PLATFORM_SNAPSHOT_READ,
        unaligned_request + 1u,
        sizeof(unaligned_source),
        system_output,
        sizeof(system_output),
        &system_output_bytes,
        &system_error) == DAK_SYSTEM_OK);
    assert(system_output_bytes == sizeof(system_output));
    assert(system_output[1] == DAK_PLATFORM_DOMAIN_MEMORY);
    assert(system_output[2] == 18 && system_output[4] == 6);

    system_host.granted_capabilities = 0u;
    assert(dak_system_invoke(
        &system_host,
        DAK_SYSTEM_PLATFORM_SNAPSHOT_READ,
        &request,
        sizeof(request),
        system_output,
        sizeof(system_output),
        &system_output_bytes,
        &system_error) == DAK_SYSTEM_ACCESS_DENIED);

    const DakDabi64Value bad_domain[3] = {
        integer_argument(2u), integer_argument(17u), integer_argument(1u)
    };
    assert(dak_dabi64_invoke(
        &host, dak_dabi64_platform_module_v1(), bad_domain, 3u, &result) ==
        DAK_DABI64_EXECUTION_ERROR);

    assert(test_host.allocations == test_host.releases);
}

static void test_snapshot_integer_precision_boundary(void) {
    DakPlatformSnapshotV1 snapshot = {0};
    snapshot.abi_version = DAK_PLATFORM_ABI_VERSION;
    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.domain = DAK_PLATFORM_DOMAIN_BOOT;
    snapshot.metric_count = 1u;
    snapshot.generation = DAK_PLATFORM_MAX_SAFE_INTEGER + 1u;
    snapshot.metrics[0] = 1u;
    assert(dak_platform_snapshot_validate(&snapshot) == DAK_PLATFORM_OVERFLOW);
    snapshot.generation = 1u;
    snapshot.metrics[0] = DAK_PLATFORM_MAX_SAFE_INTEGER + 1u;
    assert(dak_platform_snapshot_validate(&snapshot) == DAK_PLATFORM_OVERFLOW);
}

static void test_argument_validation(void) {
    TestDabiHost context = {0};
    const DakDabi64HostV1 host = {
        DAK_DABI64_ABI_VERSION,
        (uint32_t)sizeof(DakDabi64HostV1),
        &context,
        test_allocate,
        test_release,
        test_log
    };
    DakDabi64Value result = {0};
    const DakDabi64Value wrong_kind[3] = {
        {DAK_DABI64_VALUE_BOOL, 0u, 1u, 0u},
        integer_argument(1u),
        integer_argument(1u)
    };
    const DakDabi64Value valid[3] = {
        integer_argument(1u), integer_argument(1u), integer_argument(1u)
    };
    assert(dak_dabi64_invoke(
        &host, dak_dabi64_platform_module_v1(), valid, 2u, &result) ==
        DAK_DABI64_INVALID_ARGUMENT);
    assert(dak_dabi64_invoke(
        &host, dak_dabi64_platform_module_v1(), wrong_kind, 3u, &result) ==
        DAK_DABI64_INVALID_VALUE);
}

int main(void) {
    test_native_providers_and_dabi64_dispatch();
    test_snapshot_integer_precision_boundary();
    test_argument_validation();
    puts("Duck platform native providers and DABI64 dispatch tests passed");
    return 0;
}
