#include "desktop_services.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int increment_handler(
    void *context,
    uint16_t feature_id,
    const DakDesktopPrincipal *principal,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    uint32_t value;
    (void)context;
    if (feature_id == 0u || principal == NULL || input == NULL ||
        input_size != sizeof(value) || output_size == NULL) {
        return -1;
    }
    memcpy(&value, input, sizeof(value));
    if (output_capacity < sizeof(value) || output == NULL) {
        *output_size = sizeof(value);
        return 0;
    }
    ++value;
    memcpy(output, &value, sizeof(value));
    *output_size = sizeof(value);
    return 0;
}

static DakDesktopRequest make_request(
    uint16_t feature_id,
    uint64_t request_id,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    DakDesktopRequest request = {
        DAK_DESKTOP_SERVICE_ABI_VERSION,
        (uint32_t)sizeof(DakDesktopRequest),
        feature_id,
        0u,
        request_id,
        input,
        input_size,
        output,
        output_capacity,
        output_size
    };
    return request;
}

static DakDesktopProvider make_shell_provider(uint32_t payload_limit) {
    DakDesktopProvider provider = {
        DAK_DESKTOP_SERVICE_ABI_VERSION,
        (uint32_t)sizeof(DakDesktopProvider),
        DAK_DESKTOP_SERVICE_SHELL,
        payload_limit,
        DAK_DESKTOP_CAP_SHELL_OBSERVE |
            DAK_DESKTOP_CAP_SHELL_CONTROL |
            DAK_DESKTOP_CAP_IDENTITY_MANAGE,
        NULL,
        increment_handler
    };
    return provider;
}

static int test_feature_catalog_mapping(void) {
    CHECK(dak_desktop_feature_count() == 130u);
    CHECK(dak_desktop_feature_service(1u) == DAK_DESKTOP_SERVICE_SHELL);
    CHECK(dak_desktop_feature_service(20u) == DAK_DESKTOP_SERVICE_SHELL);
    CHECK(dak_desktop_feature_service(21u) == DAK_DESKTOP_SERVICE_WINDOW);
    CHECK(dak_desktop_feature_service(35u) == DAK_DESKTOP_SERVICE_WINDOW);
    CHECK(dak_desktop_feature_service(36u) == DAK_DESKTOP_SERVICE_FILESYSTEM);
    CHECK(dak_desktop_feature_service(55u) == DAK_DESKTOP_SERVICE_FILESYSTEM);
    CHECK(dak_desktop_feature_service(56u) == DAK_DESKTOP_SERVICE_SETTINGS);
    CHECK(dak_desktop_feature_service(75u) == DAK_DESKTOP_SERVICE_SETTINGS);
    CHECK(dak_desktop_feature_service(76u) == DAK_DESKTOP_SERVICE_SECURITY);
    CHECK(dak_desktop_feature_service(90u) == DAK_DESKTOP_SERVICE_SECURITY);
    CHECK(dak_desktop_feature_service(91u) == DAK_DESKTOP_SERVICE_ADMINISTRATION);
    CHECK(dak_desktop_feature_service(110u) == DAK_DESKTOP_SERVICE_ADMINISTRATION);
    CHECK(dak_desktop_feature_service(111u) == DAK_DESKTOP_SERVICE_DEVICES);
    CHECK(dak_desktop_feature_service(129u) == DAK_DESKTOP_SERVICE_DEVICES);
    CHECK(dak_desktop_feature_service(130u) == DAK_DESKTOP_SERVICE_POWER);
    CHECK(dak_desktop_feature_service(0u) == DAK_DESKTOP_SERVICE_INVALID);
    CHECK(dak_desktop_feature_service(131u) == DAK_DESKTOP_SERVICE_INVALID);
    CHECK(dak_desktop_feature_capability(1u) == DAK_DESKTOP_CAP_SHELL_OBSERVE);
    CHECK(dak_desktop_feature_capability(20u) == DAK_DESKTOP_CAP_IDENTITY_MANAGE);
    CHECK(dak_desktop_feature_capability(130u) == DAK_DESKTOP_CAP_POWER_CONTROL);
    CHECK(dak_desktop_feature_capability(131u) == 0u);
    return 1;
}

static int test_provider_registration(void) {
    DakDesktopRegistry registry;
    DakDesktopProvider provider = make_shell_provider(64u);
    DakDesktopProvider invalid = provider;

    CHECK(dak_desktop_registry_init(&registry) == DAK_DESKTOP_STATUS_OK);
    CHECK(dak_desktop_registry_provider_count(&registry) == 0u);
    CHECK(dak_desktop_provider_register(&registry, &provider) == DAK_DESKTOP_STATUS_OK);
    CHECK(dak_desktop_registry_provider_count(&registry) == 1u);
    CHECK(dak_desktop_provider_register(&registry, &provider) == DAK_DESKTOP_STATUS_DUPLICATE_PROVIDER);

    invalid.service_id = 99u;
    CHECK(dak_desktop_provider_register(&registry, &invalid) == DAK_DESKTOP_STATUS_INVALID_ARGUMENT);
    invalid = provider;
    invalid.max_payload_bytes = DAK_DESKTOP_MAX_PAYLOAD_BYTES + 1u;
    CHECK(dak_desktop_provider_register(&registry, &invalid) == DAK_DESKTOP_STATUS_INVALID_ARGUMENT);
    invalid = provider;
    invalid.supported_capabilities |= DAK_DESKTOP_CAP_POWER_CONTROL;
    CHECK(dak_desktop_provider_register(&registry, &invalid) == DAK_DESKTOP_STATUS_ACCESS_DENIED);
    invalid = provider;
    invalid.abi_version = 99u;
    CHECK(dak_desktop_provider_register(&registry, &invalid) == DAK_DESKTOP_STATUS_UNSUPPORTED_ABI);
    return 1;
}

static int test_dispatch_authority_and_bounds(void) {
    DakDesktopRegistry registry;
    DakDesktopProvider provider = make_shell_provider(64u);
    DakDesktopPrincipal principal = {
        42u, 3u, DAK_DESKTOP_CAP_SHELL_OBSERVE,
        DAK_DESKTOP_PRINCIPAL_SESSION_ACTIVE, 0u
    };
    uint32_t input = 41u;
    uint32_t output = 0u;
    size_t output_size = 0u;
    DakDesktopRequest request = make_request(
        1u, 100u, &input, sizeof(input), &output, sizeof(output), &output_size
    );

    CHECK(dak_desktop_registry_init(&registry) == DAK_DESKTOP_STATUS_OK);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) ==
        DAK_DESKTOP_STATUS_PROVIDER_UNAVAILABLE);
    CHECK(dak_desktop_provider_register(&registry, &provider) == DAK_DESKTOP_STATUS_OK);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_OK);
    CHECK(output == 42u && output_size == sizeof(output));

    request = make_request(2u, 101u, &input, sizeof(input), &output, sizeof(output), &output_size);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_ACCESS_DENIED);

    principal.capabilities |= DAK_DESKTOP_CAP_SHELL_CONTROL;
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_OK);

    request = make_request(20u, 102u, &input, sizeof(input), &output, sizeof(output), &output_size);
    principal.capabilities |= DAK_DESKTOP_CAP_IDENTITY_MANAGE;
    principal.flags = 0u;
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_OK);

    request = make_request(1u, 103u, &input, sizeof(input), &output, sizeof(output), &output_size);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_ACCESS_DENIED);
    principal.flags = DAK_DESKTOP_PRINCIPAL_SESSION_ACTIVE;

    request = make_request(131u, 104u, &input, sizeof(input), &output, sizeof(output), &output_size);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_UNKNOWN_FEATURE);

    request = make_request(1u, 0u, &input, sizeof(input), &output, sizeof(output), &output_size);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_INVALID_ARGUMENT);

    request = make_request(1u, 105u, &input, sizeof(input), &output, sizeof(output), &output_size);
    request.input_size = DAK_DESKTOP_MAX_PAYLOAD_BYTES + 1u;
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_PAYLOAD_TOO_LARGE);

    request = make_request(1u, 106u, &input, sizeof(input), &output, 2u, &output_size);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_OUTPUT_TOO_SMALL);
    CHECK(output_size == 0u);

    request = make_request(1u, 107u, &input, sizeof(input), &output, sizeof(output), &output_size);
    principal.flags |= DAK_DESKTOP_PRINCIPAL_IN_INTERRUPT;
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_INTERRUPT_CONTEXT);
    principal.flags = DAK_DESKTOP_PRINCIPAL_SESSION_ACTIVE;

    principal.process_generation = 0u;
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) == DAK_DESKTOP_STATUS_INVALID_PRINCIPAL);
    return 1;
}

static int test_missing_provider_and_payload_policy(void) {
    DakDesktopRegistry registry;
    DakDesktopProvider provider = make_shell_provider(8u);
    DakDesktopPrincipal principal = {
        7u, 1u, DAK_DESKTOP_CAP_WINDOW_OBSERVE | DAK_DESKTOP_CAP_SHELL_OBSERVE,
        DAK_DESKTOP_PRINCIPAL_SESSION_ACTIVE, 0u
    };
    uint8_t input[16] = {0u};
    uint8_t output[16] = {0u};
    size_t output_size = 0u;
    DakDesktopRequest request = make_request(
        21u, 200u, input, sizeof(input), output, sizeof(output), &output_size
    );

    CHECK(dak_desktop_registry_init(&registry) == DAK_DESKTOP_STATUS_OK);
    CHECK(dak_desktop_provider_register(&registry, &provider) == DAK_DESKTOP_STATUS_OK);
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) ==
        DAK_DESKTOP_STATUS_PROVIDER_UNAVAILABLE);
    request.feature_id = 1u;
    request.input_size = 9u;
    CHECK(dak_desktop_dispatch(&registry, &principal, &request) ==
        DAK_DESKTOP_STATUS_PAYLOAD_TOO_LARGE);
    return 1;
}

int main(void) {
    if (!test_feature_catalog_mapping()) return 1;
    if (!test_provider_registration()) return 1;
    if (!test_dispatch_authority_and_bounds()) return 1;
    if (!test_missing_provider_and_payload_policy()) return 1;
    puts("DAK desktop kernel service tests passed");
    return 0;
}
